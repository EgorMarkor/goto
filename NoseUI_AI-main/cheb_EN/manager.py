import json
import argparse
import os
import re
import sys

import warnings
# warnings.filterwarnings("ignore")

from collections import defaultdict
import pandas as pd
import numpy as np
import importlib
from copy import deepcopy

import itertools
from itertools import chain, combinations

from cheb_EN.data_loader import ENoseDatasetLoader
from cheb_EN.filtering import low_pass_outliers_filter
from cheb_EN.data_utils import split_array, compressed_states, WindowMarker
from cheb_EN.data_seg import BaseSegModel, WindowSegModel

from cheb_EN.model import (BasicStagedModel,
                           BasicLDAModel,
                           BasicQDAModel,
                           XGBoostClassifierModel,
                           RandomForestModel,
                           LogisticRegressionModel)

from cheb_EN.visualizer import ENoseVisualizer

import cheb_EN.data_processing as preprocessor_module
import cheb_EN.data_seg as seg_module
import cheb_EN.data_features as features_module
import cheb_EN.model as models_module

from sklearn.model_selection import train_test_split
from sklearn.metrics import confusion_matrix, classification_report, accuracy_score, recall_score

from datetime import datetime

import matplotlib.patches as mpl_patches
import matplotlib.pyplot as plt
import seaborn as sns

import colorama

import pickle
import shutil
import tqdm
from statistics import mode


class ENosePipelineManager:

    def __init__(self, config, label):
        self.config = config
        self.configured_label = label
        self.prepare_output_folder()

        if 'gas_label_field' in self.config:
            self.gas_label_field = self.config['gas_label_field']
        else:
            self.gas_label_field = 'Gas name'

        self.loader = ENoseDatasetLoader()

        self.preprocessor_chain = []
        if 'preprocessor' in config:
            for class_name in self.config['preprocessor']:
                PreprocessorModelClass = getattr(preprocessor_module, class_name)
                self.preprocessor_chain.append(PreprocessorModelClass(**self.config['preprocessor_params'][class_name]))

        if 'seg_model' in config:
            SegModelClass = getattr(seg_module, self.config['seg_model'])
            self.seg_model = SegModelClass(**self.config['seg_model_params'],
                                           **{'gas_label_field': self.gas_label_field})  # WindowSegModel(W=100) or BaseSegModel()

        if 'gas_labels' in self.config:
            self.gas_labels = self.config['gas_labels']
            self.gas_codes = dict()
            for i in range(len(self.gas_labels)):
                self.gas_codes[self.gas_labels[i][0]] = i  # needed for multistaged
                for ll in self.gas_labels[i][1]:
                    self.gas_codes[ll] = i

        if 'feature_extractor' in config:
            FeatureExtractorClass = getattr(features_module, self.config['feature_extractor'])
            kwargs = {**self.config['feature_extractor_params'],
                      **{'gas_codes': self.gas_codes},
                      **{'gas_label_field': self.gas_label_field}}
            self.feature_extractor = FeatureExtractorClass(**kwargs)

        if 'model' in config:
            self.model = self.init_model()

        if 'classification' in config:
            self.vis = ENoseVisualizer(self.config, self.gas_labels, self.save_folder_path)

        self.train_sources = []
        self.test_sources = []

        if 'train_sources' in self.config:
            self.train_sources = [self.config['data'][idx] for idx in self.config['train_sources']]
        if 'test_sources' in self.config:
            self.test_sources = [self.config['data'][idx] for idx in self.config['test_sources']]
        if 'validation_sources' in self.config:
            self.validation_sources = [self.config['data'][idx] for idx in self.config['validation_sources']]

        self.no_quantization = False
        if 'no_quantization' in self.config:
            self.no_quantization = True

    def init_model(self):
        ModelClass = getattr(models_module, self.config['model'])

        if self.config['model'] in ['BasicStagedModel']:
            kwargs = {**self.config['model_params'], **{'gas_label_field': self.gas_label_field}}

        else:
            kwargs = self.config['model_params']

        return ModelClass(**kwargs)

    def prepare_output_folder(self):
        self.save_folder_path = self.configured_label
        if os.path.exists(self.configured_label):
            shutil.rmtree(self.configured_label)
        os.mkdir(self.configured_label)

    #              i +1 +2
    # true  0 0 0 [0  1  1] 1 1
    # class 0 0 0  0 (0  1) 0 0
    # means first_sample_stats[(0, 1)] += 1
    def compute_first_sample_stats(self, true_labels, classified):
        first_sample_stats = {(0, 0): 0,
                              (0, 1): 0,
                              (1, 0): 0,
                              (1, 1): 0}

        for i in range(0, len(true_labels) - 2):
            if true_labels[i] == 0 and true_labels[i + 1] == 1 and true_labels[i + 2] == 1:  # first two samples
                first_sample_stats[(classified[i + 1], classified[i + 2])] += 1

        return first_sample_stats

    def compute_recalls(self, store_states, store_predictions):
        cnt, recognized = defaultdict(int), defaultdict(int)

        for i in range(0, len(store_states)):
            cnt[store_states[i]] += 1
            if store_predictions[i] == 1:
                recognized[store_states[i]] += 1

        # print("recognized", recognized)
        for l in self.gas_labels[0][1]:
            recognized.pop(l)  # pop air

        for k, v in recognized.items():
            recognized[k] = v / cnt[k]

        return recognized

    def make_test_report_by_results(self,
                                    df_results,
                                    no_quantization=False):

        print('Full report (by results)')

        for s, dff in df_results.groupby('sources'):

            classified = list(dff['y_hat'])
            true_labels = list(dff['y_test'])
            true_states = list(dff['states'])
            timestamps = list(dff['timestamps'])

            labels, gas_order, cnt = {}, [], 0
            for state in true_states:
                if not state in labels:
                    labels[state] = cnt
                    gas_order.append(state)
                    cnt += 1

            true_states = [labels[item] for item in true_states]

            last_idx, first_idx = {}, {}

            for i, state in enumerate(true_states):
                last_idx[state] = i

                if not state in first_idx:
                    first_idx[state] = i

            partition, offset = [0], 50
            for i in range(1, len(labels)):
                partition.append(last_idx[i] + offset)
            partition[-1] = min(partition[-1], len(true_states))

            # print(partition)
            # print(s, gas_order)

            bounded_intervals = []
            for i in range(1, len(labels)):
                l, r = max(0, first_idx[i] - offset), min(last_idx[i] + offset, len(true_states))
                # print(l, r)
                bounded_intervals.append((l, r))

            bar = np.stack((true_labels, classified))

            if no_quantization is False:
                bar[0, :] += len(self.gas_labels)  # for contrast

            data_partition, timestamps_partition = [], []

            for i in range(0, len(bounded_intervals)):
                l, r = bounded_intervals[i]

                data_partition.append(bar[:, l:r])
                timestamps_partition.append(timestamps[l:r])

            svg_flag = False
            if 'save_svg' in self.config:
                svg_flag = True

            self.vis.plot_classification_report(data_partition,
                                                self.config['classification'],
                                                label=s.split('/')[-1],
                                                part_names=gas_order[1:],
                                                timestamps=timestamps_partition,
                                                save_folder_path=self.save_folder_path,
                                                save_in_svg=svg_flag,
                                                no_quantization=no_quantization)  # !?

    def do_train_test_split(self, data_feat, train_sources=None, test_sources=None):
        if train_sources is not None:
            train_sources_used = train_sources
        else:
            train_sources_used = self.train_sources

        if test_sources is not None:
            test_sources_used = test_sources
        else:
            test_sources_used = self.test_sources

        translator = self.gas_codes

        X_train, X_test, y_train, y_test = [], [], [], []
        train_source_labels, test_source_labels = [], []
        train_times, test_times = [], []
        train_states, test_states = [], []

        for i, dff in data_feat.groupby('source'):
            df_copy = deepcopy(dff.drop(['label', 'source', 'timestamp'], axis=1))
            sources, times = list(dff['source']), list(dff['timestamp'])
            states = list(dff['label'])
            labels = np.array([translator[item] for item in states])

            if i in train_sources_used:
                X_train.append(df_copy)
                y_train.append(labels)

                train_source_labels.append(sources)
                train_states.append(states)
                train_times.append(times)

            elif i in test_sources_used:
                X_test.append(df_copy)
                y_test.append(labels)

                test_source_labels.append(sources)
                test_states.append(states)
                test_times.append(times)

        if len(y_train) > 0:
            X_train, y_train = np.concatenate(X_train), np.concatenate(y_train)
        if len(y_test) > 0:
            X_test, y_test = np.concatenate(X_test), np.concatenate(y_test)

        train_source_labels = sum(train_source_labels, [])
        test_source_labels = sum(test_source_labels, [])

        train_states = sum(train_states, [])
        test_states = sum(test_states, [])

        train_times = sum(train_times, [])
        test_times = sum(test_times, [])

        return X_train, X_test, y_train, y_test, train_source_labels, test_source_labels, train_states, test_states, train_times, test_times

    def test_model(self, X_test, y_test, test_class, no_dump=False, print_report=True):

        target_names = [l[0] for l in self.gas_labels]

        if self.config['classification'] == 'multiclass' and self.config['seg_model'] != 'WindowSegModel':
            # pop air
            # print(test_class)
            target_names.pop(0)
            test_class += 1

        conf_matrix = confusion_matrix(y_test, test_class)
        # print(set(y_test), set(test_class), target_names)

        if print_report:
            score = accuracy_score(y_test, test_class)
            print('Test score: ', score)
            print('Confusion matrix: \n', conf_matrix)
            report = classification_report(y_test, test_class, labels=[index for index, name in enumerate(target_names)], target_names=target_names, digits=3)
            print('Summary:\n', report)

        report_dict = classification_report(y_test, test_class, labels=[index for index, name in enumerate(target_names)], target_names=target_names, output_dict=True, digits=3)

        if no_dump is False:
            with open(os.path.join(self.save_folder_path, 'report_matrix.txt'), 'w') as f:
                f.write(report)

            # self.export_to_latex(report_dict)

            with open(os.path.join(self.save_folder_path, 'stats.json'), 'w') as f:
                json.dump({
                    'score': score,
                    'confusion_matrix': conf_matrix.tolist(),
                    'report': report_dict
                },
                    f,
                    indent=1
                )

        return report_dict, conf_matrix.tolist(), test_class

    def setup_feature_table(self):
        # setup data for context
        if not self.config['feature_extractor'] in ['LookUpTableExtractor']:
            data = self.loader.run(self.config['data'])
            # -> [pd.Dataframe, pd.DataFrame, ...] per source

            data_df = data
            for pr_obj in self.preprocessor_chain:
                data_df = pr_obj.run(data_df)
            # -> [pd.Dataframe, pd.DataFrame, ...] per source

            data_seg = self.seg_model.run(data_df, self.gas_codes)
            # -> [pd.Dataframe, pd.DataFrame, ...] per sample

        else:
            print('LookUpTableExtractor mode used, no data processing stage...')
            data_seg = None

        # if LookUpTableExtractor, then data_seg is fictituous
        data_feat = self.feature_extractor.extract(data_seg)
        # -> pd.Dataframe (row per sample)
        return data_feat

    # wrapper for compute_first_sample_stats
    def compute_first_sample_stats_at_once(self, y_test, y_hat):
        fs = self.compute_first_sample_stats(y_test, y_hat)
        # fs:
        # { (0, 0) : n1,
        #   (0, 1) : n2,
        # ...
        counter = 0

        for k, v in fs.items():
            counter += v

        for k, v in fs.items():
            if counter != 0:
                fs[k] /= counter
            else:
                print('No samples found.')
                fs[k] = 0
        return fs

    def save_results(self, table_columns, data_columns):
        classification_results = pd.DataFrame(table_columns)
        classification_results.to_csv(os.path.join(self.save_folder_path, 'classification_results.csv'))

        if 'save_dot_plot' in self.config and self.config['save_dot_plot'] == "Yes":
            self.vis.save_dot_plot(pd.DataFrame(data_columns))
        if 'save_dot_plot_square' in self.config and self.config['save_dot_plot_square'] == "Yes":
            self.vis.save_dot_plot_square(pd.DataFrame(data_columns))

    def run_singlestaged(self):
        data = self.loader.run(self.config['data'])

        if self.config['use_fake_window']:
            for data_item_index, data_item in enumerate(data):
                row_to_duplicate = data_item.iloc[0]
                window = self.config['seg_model_params']['W']
                duplicate_rows = pd.DataFrame([row_to_duplicate] * (window - 1), columns=data_item.columns)
                data[data_item_index] = pd.concat([duplicate_rows, data_item], ignore_index=True)

        # -> [pd.Dataframe, pd.DataFrame, ...] per source

        data_df = data
        for pr_obj in self.preprocessor_chain:
            data_df = pr_obj.run(data_df)
        # -> [pd.Dataframe, pd.DataFrame, ...] per source

        data_seg = self.seg_model.run(data_df, self.gas_codes)
        # -> [pd.Dataframe, pd.DataFrame, ...] per sample

        with open(self.config['singlestaged']['model_path'], 'rb') as f_model:
            data = pickle.load(f_model)

            self.feature_extractor = data['feature_extractor']
            self.model = data['model']

        data_feat = self.feature_extractor.extract(data_seg)

        states_col = list(data_feat['label'])
        timest_col = list(data_feat['timestamp'])
        source_col = list(data_feat['source'])

        tests = data_feat.drop(['label', 'source', 'timestamp'], axis=1).values

        y_p = self.model.get_probabilities(tests)
        y_hat = np.argmax(y_p, axis=1)

        if self.config['classification'] == 'binary':
            y_p = y_p[:, 1]
        else:
            y_p = np.sum(y_p[:, 1:], axis=1)

        table_columns = {
            'datetime': timest_col,
            'label': states_col,
            'recognised': [self.gas_labels[i][0] for i in y_hat],
            'gas_probability': y_p
        }
        data_columns = {
            'y_hat': y_hat,
            'y_test': [self.gas_codes[state] for state in states_col],
            'p_gas': y_p,
            'states': states_col,
            'sources': source_col,
            'timestamps': timest_col
        }
        self.save_results(table_columns, data_columns)
        self.save_config()

    # main pipeline        
    def run(self):
        # prepare features in dataframe, basic block of code
        data_feat = self.setup_feature_table()
        # -> pd.Dataframe (row per sample)

        if 'generate_lookup' in self.config:
            data_feat.to_csv(os.path.join(self.save_folder_path, 'lookup_table.csv'), index=False)

        if self.config['feature_extractor'] in ['BaseExtractor']:
            data_labels = data_feat['label']
            data_feat_array = data_feat.drop(['label', 'source', 'timestamp'], axis=1).values

            self.vis.plot_single_feat_stats(data_feat_array,
                                            data_labels,
                                            self.save_folder_path,
                                            columns=self.feature_extractor.columns)

        ret_tuple = self.do_train_test_split(data_feat)
        X_train, X_test, y_train, y_test, train_source_labels, test_source_labels, train_states, test_states, train_times, test_times = ret_tuple

        # TODO: this code is better, but still not good        
        if len(X_train) > 0 and len(X_test) > 0:
            self.model.train(X_train, y_train)

            y_p = self.model.get_probabilities(X_test)
            y_hat = np.argmax(y_p, axis=1)

            if self.config['classification'] == 'binary':
                y_p = y_p[:, 1]
            else:
                y_p = np.sum(y_p[:, 1:], axis=1)

            # TODO: extra output
            # function test_model doesn't really 'test model' :(  
            report, conf_m, _ = self.test_model(X_test, y_test, y_hat)

            plot_dataframe = pd.DataFrame()
            if self.config['model'] in ['BasicLDAModel', 'CombinedLDAGPModel'] and self.config['classification'] == 'multiclass':
                if self.config['model_params']['n_components'] == 2:
                    coordinates = self.model.transform(np.concatenate([X_train, X_test], axis=0))
                    plot_dataframe = pd.DataFrame(coordinates, columns=['x', 'y'])
                    labels = [self.gas_labels[y][0] for y in np.concatenate([y_train, y_test], axis=0)]
                    plot_dataframe['label'] = labels
                    self.vis.plot_lda_results(plot_dataframe, self.save_folder_path)

                    if self.config['model'] in ['BasicLDAModel']:
                        # why model should do this???
                        self.model.save_projected(X_train, y_train, X_test, y_test,
                                                  train_source_labels, test_source_labels, self.save_folder_path)
                elif self.config['model_params']['n_components'] == 3:
                    coordinates = self.model.transform(np.concatenate([X_train, X_test], axis=0))
                    plot_dataframe = pd.DataFrame(coordinates, columns=['x', 'y', 'z'])
                    labels = [self.gas_labels[y][0] for y in np.concatenate([y_train, y_test], axis=0)]
                    plot_dataframe['label'] = labels
                    self.vis.plot_lda_results(plot_dataframe, self.save_folder_path)


            with open(os.path.join(self.save_folder_path, 'trained_model.pkl'), 'wb') as f_model:
                pickle.dump({'model': self.model, 'feature_extractor': self.feature_extractor, 'plot_dataframe': plot_dataframe}, f_model)

            results_df = {'y_hat': y_hat,
                          'y_test': y_test,
                          'p_gas': y_p,
                          'states': test_states,
                          'sources': test_source_labels,
                          'timestamps': test_times}

            if not (self.config['feature_extractor'] in ['BaseExtractor']):
                y_show = y_hat
                if self.no_quantization is True:
                    y_show = y_p  # self.model.evaluate(X_test, prob=True)[:, 1]

                self.make_test_report_by_results(pd.DataFrame(results_df), no_quantization=self.no_quantization)

            self.save_results(results_df, results_df)

            if self.config['classification'] == 'binary':
                fs = self.compute_first_sample_stats_at_once(y_test, y_hat)
                print(f'First samples stats: {fs}')
                self.save_fs_stats(fs)

                # cr = self.compute_recalls(test_states, y_hat)
                # self.save_recalls_per_gas(cr)
                #
                # print(f'Recalls: {cr}')

        self.save_config()
        # self.log_feature_extractor_code()

    def save_fs_stats(self, fs):
        with open(os.path.join(self.save_folder_path, 'fs_stats.txt'), 'w') as f:
            f.write('First samples stats: \n')

            for k, v in fs.items():
                f.write(f'{k}: {v}\n')

    def save_recalls_per_gas(self, cr):
        with open(os.path.join(self.save_folder_path, 'recalls_by_gas.txt'), 'w') as f:
            f.write('Gas-specific recalls:\n')

            for k, v in cr.items():
                f.write(f'{k}: {np.round(v, 3)}\n')

    def run_correlation_research(self):
        # self.prepare_output_folder()

        # setup data for context
        data = self.loader.run(self.config['data'])
        # -> [pd.Dataframe, pd.DataFrame, ...] per source, what is directory   

        data_df = data
        for pr_obj in self.preprocessor_chain:
            data_df = pr_obj.run(data_df)
        # -> [pd.Dataframe, pd.DataFrame, ...] per source

        data_seg = self.seg_model.run(data_df, self.gas_codes)
        # -> [pd.Dataframe, pd.DataFrame, ...] per sample

        self.feature_extractor.features_to_compute = self.feature_extractor.features_available

        data_feat = self.feature_extractor.extract(data_seg)
        # -> pd.Dataframe (row per sample)

        copy_df = deepcopy(data_feat)
        data_X = copy_df.drop(['label', 'source', 'timestamp'], axis=1)

        cov = np.corrcoef(data_X.values, rowvar=False)

        col_names = data_X.columns.tolist()

        fig, ax = plt.subplots(1, 1, figsize=(12, 12))

        fig.suptitle('Feature covariances', fontsize=15)

        # ax[0].set_axis_off()
        ax.imshow(cov, cmap='Blues')
        # ax[0].set_title( ... )

        ax.set_xticks(range(0, len(col_names)))
        ax.set_yticks(range(0, len(col_names)))

        ax.set_xticklabels(col_names, rotation='vertical')
        ax.set_yticklabels(col_names)

        plt.tight_layout()
        plt.savefig(os.path.join(self.save_folder_path, f'feature_covariance.png'), facecolor='white', transparent=False, dpi=250)

    def run_parameters_optimization(self):

        if self.config['parameters_optimization'] == 'full_search_optimization':
            self.run_full_search_optimization()
        elif self.config['parameters_optimization'] == 'greedy_excluding_optimization':
            self.run_greedy_excluding_search()
        elif self.config['parameters_optimization'] == 'greedy_inclusion_optimization':
            self.run_greedy_inclusion_search()

    #  TODO  автоматически генерировать таблицу,
    #   сделать стохастический перебор
    def save_optimization_report(self, best_sets, feature_extractor, extra_text=None):

        """
        :param feature_extractor: feature_extractor built from lookup table
        :param best_sets: list of tuples ((sensors, features), metric_value)
        :return:
        """

        target_names = [l[0] for l in self.gas_labels]

        print('Best combinations:')
        for param in best_sets:
            print(param)

        self.save_config()

        with open(os.path.join(self.save_folder_path, 'optimization_report.txt'), 'w') as report_file:
            report_file.write('{:>30}'.format('Best combination:'))
            report_file.write('\n\n')

            for i, param in enumerate(list(zip(*best_sets))[0]):

                feature_extractor.selected_indexes = param[0]
                feature_extractor.features_to_compute = param[1]

                data = feature_extractor.extract()

                print(f'\n\nModel {param}    № {i + 1} \n\n')

                report_file.write(f'\n\n№ {i + 1} Sensors {param[0]}, features {param[1]}\n\n')
                if 'validation_sources' in self.config:
                    print('Validation:')
                    X_train, X_test, y_train, y_test, train_source_labels, test_source_labels, _, _, _, _ = \
                        self.do_train_test_split(data, train_sources=self.train_sources,
                                                 test_sources=self.validation_sources)
                    self.model.train(X_train, y_train)

                    if self.no_quantization is False:
                        y_hat = self.model.evaluate(X_test)

                    conf_matrix = confusion_matrix(y_test, y_hat)
                    report_table = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names)
                    # first_point_stat = self.compute_first_sample_stats_at_once(y_test, y_hat)
                    print(conf_matrix)
                    print(report_table)
                    # for points in first_point_stat:
                    #     print(f'{points}: {first_point_stat[points]}')

                    report_file.write('Validation set:\n\n')
                    # for points in first_point_stat:
                    #     report_file.write(f'{str(points)}: {str(first_point_stat[points])}\n')
                    report_file.write('\n\n')
                    report_file.write(str(conf_matrix))
                    report_file.write('\n\n')
                    report_file.write(report_table)

                print('Test set:')

                X_train, X_test, y_train, y_test, train_source_labels, test_source_labels, _, _, _, _ = \
                    self.do_train_test_split(data)
                self.model.train(X_train, y_train)
                if self.no_quantization is False:
                    y_hat = self.model.evaluate(X_test)
                conf_matrix = confusion_matrix(y_test, y_hat)
                report_table = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names)
                # first_point_stat = self.compute_first_sample_stats_at_once(y_test, y_hat)

                print(conf_matrix)
                print(report_table)
                # for points in first_point_stat:
                #     print(f'{points}: {first_point_stat[points]}')
                report_file.write('\n\nTest set:\n\n')
                # for points in first_point_stat:
                #     report_file.write(f'{str(points)}: {str(first_point_stat[points])}\n')
                report_file.write('\n\n')
                report_file.write(str(conf_matrix))
                report_file.write('\n\n')
                report_file.write(report_table)

            if extra_text is not None:
                report_file.write('\n\n\n')
                report_file.write(extra_text)

    #              i +1 +2
    # true  0 0 0 [0  1  1] 1 1
    # class 0 0 0  0 (0  1) 0 0
    # means first_sample_stats[(0, 1)] += 1
    def compute_first_sample_stats(self, true_labels, classified):
        first_sample_stats = {(0, 0): 0,
                              (0, 1): 0,
                              (1, 0): 0,
                              (1, 1): 0}

        for i in range(0, len(true_labels) - 2):
            if true_labels[i] == 0 and true_labels[i + 1] == 1 and true_labels[i + 2] == 1:  # first two samples
                first_sample_stats[(classified[i + 1], classified[i + 2])] += 1

        return first_sample_stats

    def compute_first_sample_stats_multi(self, true_labels, classified):
        first_sample_stats = {(0, 0): 0,
                              (0, 1): 0,
                              (1, 0): 0,
                              (1, 1): 0}

        for i in range(0, len(true_labels) - 2):
            if true_labels[i] == 0 and true_labels[i + 1] != 0 and true_labels[i + 2] != 0:
                first = 0 if true_labels[i + 1] != classified[i + 1] else 1
                second = 0 if true_labels[i + 2] != classified[i + 2] else 1
                first_sample_stats[(first, second)] += 1

        return first_sample_stats

    def compute_first_sample_stats_at_once(self, y_test, y_hat, classification='binary'):
        if classification == 'binary':
            fs = self.compute_first_sample_stats(y_test, y_hat)
        else:
            fs = self.compute_first_sample_stats_multi(y_test, y_hat)
        # fs:
        # { (0, 0) : n1,
        #   (0, 1) : n2,
        # ...

        counter = 0

        for k, v in fs.items():
            counter += v

        for k, v in fs.items():
            if counter != 0:
                fs[k] /= counter
            else:
                print('No samples found.')
                fs[k] = 0

        return fs

    def _calculate_metric(self, y_test, y_hat, metric_type, target_names):
        if self.config['classification'] == 'binary':
            if metric_type == 'recall':
                return recall_score(y_test, y_hat, average='binary')
            elif metric_type == 'macro_avg':
                report = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names, output_dict=True)
                return report['macro avg']['f1-score']
            elif metric_type == 'avg_with_first_stats':
                report = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names, output_dict=True)
                first_sample_stats = self.compute_first_sample_stats_at_once(y_test, y_hat,
                                                                             classification=self.config['classification'])
                return 5 / (2 / (report[self.gas_labels[1][0]]['recall'] + 0.0000001) +
                            2 / (report[self.gas_labels[1][0]]['precision'] + 0.0000001) +
                            1 / (first_sample_stats[(1, 1)] + first_sample_stats[(0, 1)] + 0.0000001))
        else:
            if metric_type == 'recall':
                return recall_score(y_test, y_hat, average='macro')
            elif metric_type == 'macro_avg':
                report = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names, output_dict=True)
                return report['macro avg']['f1-score']
            elif metric_type == 'avg_with_first_stats':
                report = classification_report(y_test, y_hat, labels=[index for index, name in enumerate(target_names)], target_names=target_names, output_dict=True)
                first_sample_stats = self.compute_first_sample_stats_at_once(y_test, y_hat,
                                                                             classification=self.config['classification'])
                return 5 / (2 / (report['macro avg']['recall'] + 0.0000001) +
                            2 / (report['macro avg']['precision'] + 0.0000001) +
                            1 / (first_sample_stats[(1, 1)] + first_sample_stats[(0, 1)] + 0.0000001))

    def _train_validation_test_split(self, feature_extractor, sensors_list, features_list):

        feature_extractor.selected_indexes = sensors_list
        feature_extractor.features_to_compute = features_list

        data = feature_extractor.extract()

        if 'validation_sources' in self.config:
            X_train, X_test, y_train, y_test, _, _, _, _, _, _ = \
                self.do_train_test_split(data, train_sources=self.train_sources,
                                         test_sources=self.validation_sources)
        else:
            X_train, X_test, y_train, y_test, _, _, _, _, _, _ = \
                self.do_train_test_split(data)

        return X_train, X_test, y_train, y_test

    def run_full_search_optimization(self):

        sensors_set = set(self.config["feature_extractor_params"]["selected_indexes"])
        features_set = set(self.config["feature_extractor_params"]["selected_features"])

        sensors_fixed_set = set(self.config["feature_extractor_params"]["fixed_indexes"])
        features_fixed_set = set(self.config["feature_extractor_params"]["fixed_features"])

        if "only_indexes" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_indexes"] == "Yes":
            features_fixed_set = features_set
        if "only_features" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_features"] == "Yes":
            sensors_fixed_set = sensors_set

        lookup_table_path = self.config["feature_extractor_params"]["lookup_table_path"]

        var_sensors = sensors_set.difference(sensors_fixed_set)
        var_features = features_set.difference(features_fixed_set)

        if len(features_fixed_set) == 0:
            start_features_index = 1
        else:
            start_features_index = 0

        if len(sensors_fixed_set) == 0:
            start_sensors_index = 1
        else:
            start_sensors_index = 0

        sensors_comb = chain.from_iterable([combinations(var_sensors, i) for i in range(start_sensors_index,
                                                                                        len(var_sensors) + 1)])

        sensors_fixed_set = tuple(sensors_fixed_set)
        features_fixed_set = tuple(features_fixed_set)

        len_all_combinations = (2 ** (len(sensors_set) - len(sensors_fixed_set)) - start_sensors_index) * \
                               (2 ** (len(features_set) - len(features_fixed_set)) - start_features_index)

        target_names = [l[0] for l in self.gas_labels]

        feature_extractor = features_module.LookUpTableExtractor(selected_indexes=sensors_set,
                                                                 features_to_compute=features_set,
                                                                 lookup_table_path=lookup_table_path)

        feature_extractor.load_data()

        if "number_of_best_combinations" in self.config:
            number_of_best_comb = self.config["number_of_best_combinations"]
        else:
            number_of_best_comb = 3

        best_sets = []

        if 'metric' in self.config:
            metric_type = self.config['metric']
        else:
            metric_type = 'recall'

        i = 0
        for sensors in sensors_comb:

            features_comb = chain.from_iterable([combinations(var_features, i) for i in range(start_features_index,
                                                                                              len(var_features) + 1)])
            for features in features_comb:
                i += 1
                param = (sensors + sensors_fixed_set, features + features_fixed_set)

                X_train, X_test, y_train, y_test = \
                    self._train_validation_test_split(feature_extractor, param[0], param[1])

                print(f'\n\nМодель {param}    № {i} из {len_all_combinations}\n\n')

                self.model.train(X_train, y_train)

                if self.no_quantization is False:
                    y_hat = self.model.evaluate(X_test)

                metric = self._calculate_metric(y_test, y_hat, metric_type, target_names)

                if len(best_sets) < number_of_best_comb:
                    best_sets.append((param, metric))
                    if number_of_best_comb > 1:
                        best_sets.sort(reverse=True, key=lambda x: x[-1])
                else:
                    if metric > best_sets[-1][-1]:
                        best_sets[-1] = (param, metric)
                        best_sets.sort(reverse=True, key=lambda x: x[-1])
                        # тут можно чуть ускорить, если сделать алгоритм сортировки методом вставки

        self.save_optimization_report(best_sets, feature_extractor)

        return

    def run_greedy_excluding_search(self):

        sensors_set = set(self.config["feature_extractor_params"]["selected_indexes"])
        features_set = set(self.config["feature_extractor_params"]["selected_features"])

        sensors_fixed_set = set(self.config["feature_extractor_params"]["fixed_indexes"])
        features_fixed_set = set(self.config["feature_extractor_params"]["fixed_features"])

        if "only_indexes" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_indexes"] == "Yes":
            features_fixed_set = features_set
        if "only_features" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_features"] == "Yes":
            sensors_fixed_set = sensors_set

        var_sensors = sensors_set.difference(sensors_fixed_set)
        var_features = features_set.difference(features_fixed_set)

        lookup_table_path = self.config["feature_extractor_params"]["lookup_table_path"]

        target_names = [l[0] for l in self.gas_labels]
        feature_extractor = features_module.LookUpTableExtractor(selected_indexes=sensors_set,
                                                                 features_to_compute=features_set,
                                                                 lookup_table_path=lookup_table_path)

        feature_extractor.load_data()

        if "number_of_best_combinations" in self.config:
            number_of_best_comb = self.config["number_of_best_combinations"]
        else:
            number_of_best_comb = 3

        best_sets = []

        if 'metric' in self.config:
            metric_type = self.config['metric']
        else:
            metric_type = 'recall'

        metric_threshold = self.config["metric_threshold"]

        sensors_list = list(sensors_set)
        features_list = list(features_set)

        X_train, X_test, y_train, y_test = \
            self._train_validation_test_split(feature_extractor, sensors_list, features_list)

        self.model.train(X_train, y_train)

        if self.no_quantization is False:
            y_hat = self.model.evaluate(X_test)

        metric = self._calculate_metric(y_test, y_hat, metric_type, target_names)

        opt_model = (sensors_list, features_list, metric)

        changes = True
        while len(var_sensors) + len(var_features) > 0 and changes is True:

            metric = opt_model[-1]
            param = (opt_model[0], opt_model[1])

            if len(best_sets) < number_of_best_comb:
                best_sets.append((param, metric))
                if number_of_best_comb > 1:
                    best_sets.sort(reverse=True, key=lambda x: x[-1])
            else:
                if metric > best_sets[-1][-1] + metric_threshold:
                    best_sets[-1] = (param, metric)
                    best_sets.sort(reverse=True, key=lambda x: x[-1])

            changes = False

            print(var_sensors)
            print(f'Модель с сенсорами {var_sensors.union(sensors_fixed_set)} '
                  f'и признаками {var_features.union(features_fixed_set)}')

            for s in var_sensors:
                var_sensors_drop = var_sensors.difference(set([s]))

                sensors_list = list(sensors_fixed_set.union(var_sensors_drop))

                features_list = list(features_fixed_set.union(var_features))

                X_train, X_test, y_train, y_test = \
                    self._train_validation_test_split(feature_extractor, sensors_list, features_list)

                self.model.train(X_train, y_train)

                if self.no_quantization is False:
                    y_hat = self.model.evaluate(X_test)

                metric = self._calculate_metric(y_test, y_hat, metric_type, target_names)
                if metric > opt_model[-1]:
                    opt_model = (sensors_list, features_list, metric)
                    changes = True

            print()
            for f in var_features:
                var_features_drop = var_features.difference(set([f]))

                sensors_list = list(sensors_fixed_set.union(var_sensors))

                features_list = list(features_fixed_set.union(var_features_drop))

                X_train, X_test, y_train, y_test = \
                    self._train_validation_test_split(feature_extractor, sensors_list, features_list)

                self.model.train(X_train, y_train)

                if self.no_quantization is False:
                    y_hat = self.model.evaluate(X_test)

                metric = self._calculate_metric(y_test, y_hat, metric_type, target_names)
                if metric > opt_model[-1]:
                    opt_model = (sensors_list, features_list, metric)
                    changes = True

            var_sensors = set(opt_model[0]).difference(sensors_fixed_set)
            var_features = set(opt_model[1]).difference(features_fixed_set)

        self.save_optimization_report(best_sets, feature_extractor)

        return

    def run_greedy_inclusion_search(self):

        sensors_set = set(self.config["feature_extractor_params"]["selected_indexes"])
        features_set = set(self.config["feature_extractor_params"]["selected_features"])

        sensors_fixed_set = set(self.config["feature_extractor_params"]["fixed_indexes"])
        features_fixed_set = set(self.config["feature_extractor_params"]["fixed_features"])

        if "only_indexes" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_indexes"] == "Yes":
            features_fixed_set = features_set
        if "only_features" in self.config["feature_extractor_params"] and \
                self.config["feature_extractor_params"]["only_features"] == "Yes":
            sensors_fixed_set = sensors_set

        lookup_table_path = self.config["feature_extractor_params"]["lookup_table_path"]

        feature_extractor = features_module.LookUpTableExtractor(selected_indexes=sensors_set,
                                                                 features_to_compute=features_set,
                                                                 lookup_table_path=lookup_table_path)

        feature_extractor.load_data()

        if "number_of_best_combinations" in self.config:
            number_of_best_comb = self.config["number_of_best_combinations"]
        else:
            number_of_best_comb = 3

        best_sets = []

        if 'metric' in self.config:
            metric_type = self.config['metric']
        else:
            metric_type = 'recall'

        metric_threshold = self.config["metric_threshold"]

        sensors_list = list(sensors_fixed_set)
        features_list = list(features_fixed_set)
        opt_model = (sensors_list, features_list, 0)

        target_names = [l[0] for l in self.gas_labels]

        changes = True
        extra_text = 'Search history\n\n'

        var_sensors = sensors_set.difference(sensors_fixed_set)
        if len(sensors_fixed_set) > 0:
            var_sensors.add(None)
        while len(var_sensors) > 0 and changes is True:
            print(f'\nFinding the best among sensors {var_sensors}')
            changes = False
            for s in var_sensors:
                if s is None:
                    sensors = sensors_list.copy()
                else:
                    sensors = sensors_list + [s]
                print(f"Selection of features for a set of sensors {sensors}")
                feature_changes = True
                var_features = features_set.difference(features_fixed_set)
                features_list = list(features_fixed_set)
                opt_feature_model = (sensors, features_list, 0)
                if len(features_fixed_set) > 0:
                    var_features.add(None)
                while len(var_features) > 0 and feature_changes is True:
                    feature_changes = False
                    for f in var_features:
                        if f is not None:
                            features = features_list + [f]
                        else:
                            features = features_list.copy()

                        X_train, X_test, y_train, y_test = \
                            self._train_validation_test_split(feature_extractor, sensors, features)

                        self.model.train(X_train, y_train)
                        if self.no_quantization is False:
                            y_hat = self.model.evaluate(X_test)

                        metric = self._calculate_metric(y_test, y_hat, metric_type, target_names)
                        if metric > opt_feature_model[-1]:
                            opt_feature_model = (tuple(sensors), tuple(features), metric)
                            feature_changes = True

                    stroka = f"For sensors {sensors} " \
                             f"and features {opt_feature_model[1]} metric is {opt_feature_model[-1]}"
                    print(stroka)
                    extra_text += stroka
                    extra_text += '\n'

                    features_list = list(opt_feature_model[1])
                    var_features = features_set.difference(set(features_list))

                if opt_feature_model[-1] > opt_model[-1]:
                    opt_model = opt_feature_model
                    changes = True

            sensors_list = list(opt_model[0])
            var_sensors = sensors_set.difference(set(sensors_list))

            metric = opt_model[-1]
            param = (opt_model[0], opt_model[1])

            if len(best_sets) == 0:
                best_sets.append((param, metric))
                stroka = f'\n\nA set with sensors {param[0]}, ' \
                         f'features {param[1]}, metric {metric} added to the list of optimal sets.\n\n'
                print(stroka)
                extra_text += stroka
            elif metric > best_sets[-1][-1] + metric_threshold and changes is True:
                if len(best_sets) >= number_of_best_comb:
                    best_sets[-1] = (param, metric)
                else:
                    best_sets.append((param, metric))
                stroka = f'\n\nA set with sensors {param[0]}, ' \
                         f'features {param[1]}, metric {metric} added to the list of optimal sets.\n\n'
                print(stroka)
                extra_text += stroka
                best_sets.sort(reverse=True, key=lambda x: x[-1])
            else:
                changes = False

        self.save_optimization_report(best_sets, feature_extractor, extra_text)

        return

    def run_stochastic_search(self):

        print("Method currently unavailable")

        return

        sensors_set = self.config["feature_extractor_params"]["selected_indexes"]
        features_set = self.config["feature_extractor_params"]["selected_features"]

        sensors_fixed_set = []
        features_fixed_set = []

        lookup_table_path = self.config["feature_extractor_params"]["lookup_table_path"]

        sensors_comb = chain.from_iterable([combinations(sensors_set, i) for i in range(1, len(sensors_set) + 1)])
        features_comb = chain.from_iterable([combinations(features_set, i) for i in range(1, len(features_set) + 1)])

        indexes_shuffle = self.config["indexes_shuffle"]
        features_shuffle = self.config["features_shuffle"]

        feature_extractor = features_module.LookUpTableExtractor(selected_indexes=sensors_set,
                                                                 features_to_compute=features_set,
                                                                 lookup_table_path=lookup_table_path)

        feature_extractor.load_data()
        all_combinations = product(sensors_comb, features_comb)
        len_all_combinations = (2 ** (len(sensors_set) - len(sensors_fixed_set)) - 1) * \
                               (2 ** (len(features_set) - len(features_fixed_set)) - 1)

        if "number_of_best_combinations" in self.config:
            number_of_best_comb = self.config["number_of_best_combinations"]
        else:
            number_of_best_comb = 3

        best_sets = []

        if 'metric' in self.config:
            metric_type = self.config['metric']
        else:
            metric_type = 'recall'

        metric_threshold = self.config("metric_threshold")

        for i, param in enumerate(all_combinations):

            feature_extractor.selected_indexes = param[0]
            feature_extractor.features_to_compute = param[1]

            data = feature_extractor.extract()

            if 'validation_sources' in self.config:
                X_train, X_test, y_train, y_test, train_source_labels, test_source_labels = \
                    self.do_train_test_split(data, train_sources=self.train_sources,
                                             test_sources=self.validation_sources)
            else:
                X_train, X_test, y_train, y_test, train_source_labels, test_source_labels = \
                    self.do_train_test_split(data)

            print(f'\n\nМодель {param}    № {i + 1} из {len_all_combinations}\n\n')

            self.model.train(X_train, y_train)

            if self.no_quantization is False:
                y_hat = self.model.evaluate(X_test)

            report, conf_matrix, _ = self.test_model(X_test, y_test, y_hat, no_dump=True, print_report=False)

            if metric_type == 'recall':
                metric = report[self.GAS]['recall']

            if len(best_sets) < number_of_best_comb:
                best_sets.append((param, metric))
                if len(best_sets) == number_of_best_comb and number_of_best_comb > 1:
                    best_sets.sort(reverse=True, key=lambda x: x[-1])
            else:
                if metric > best_sets[-1][-1]:
                    best_sets[-1] = (param, metric)
                    best_sets.sort(reverse=True, key=lambda x: x[-1])

        self.save_optimization_report(best_sets, feature_extractor)

        return

    def run_staged_experiment(self):
        # self.prepare_output_folder()

        listed_true, listed_class, listed_bars = [], [], []
        listed_df = []

        # TODO: check for redundancy
        decoder = [gl[0] for gl in self.gas_labels]
        encoder = self.gas_codes

        self.staged_model = BasicStagedModel(**self.config['multistaged'],
                                             gas_codes=self.gas_codes,
                                             gas_decoder=decoder,
                                             gas_label_field=self.config['gas_label_field'])

        # setup data for context
        for dataset_id in self.config['test_sources']:

            test = [self.config['data'][dataset_id]]
            print('Test dataset: ', test)

            data = self.loader.run(test)
            # -> [pd.Dataframe, pd.DataFrame, ...] per source, what is directory   

            if self.config['use_fake_window']:
                for data_item_index, data_item in enumerate(data):
                    row_to_duplicate = data_item.iloc[0]
                    window = self.config['seg_model_params']['W']
                    duplicate_rows = pd.DataFrame([row_to_duplicate] * (window - 1), columns=data_item.columns)
                    data[data_item_index] = pd.concat([duplicate_rows, data_item], ignore_index=True)

            data_df = data
            for pr_obj in self.preprocessor_chain:
                data_df = pr_obj.run(data_df)

            # -> [pd.Dataframe, pd.DataFrame, ...] per source

            # this is basic segmentation with large (100-200) window
            data_seg = self.seg_model.run(data_df, self.gas_codes)
            # -> [pd.Dataframe, pd.DataFrame, ...] per sample

            staged_true, staged_class, probabilities, projections, air_probs, staged_df = self.staged_model.classify(data_seg)  # , local_data_seg, data[0])

            listed_true.append(staged_true)
            listed_class.append(staged_class)

            staged_df['y_test'] = staged_true
            staged_df['y_hat'] = staged_class
            staged_df['probabilities'] = probabilities
            staged_df['projections'] = projections
            staged_df['air_probs'] = air_probs

            # print(staged_df.head())

            listed_df.append(staged_df)

            bar = np.stack((staged_true, staged_class))
            bar[0, :] += len(self.gas_labels)

            listed_bars.append(bar)

        self.save_config()

        if 'save_report' in self.config and self.config['save_report'] == "Yes":
            staged_true = list(itertools.chain.from_iterable(listed_true))
            staged_class = list(itertools.chain.from_iterable(listed_class))

            report = classification_report(staged_true, staged_class, labels=[index for index, gl in enumerate(self.gas_labels)], target_names=[gl[0] for gl in self.gas_labels],
                                           digits=3)
            # that is not good
            report_dict = classification_report(staged_true, staged_class, labels=[index for index, gl in enumerate(self.gas_labels)], target_names=[gl[0] for gl in self.gas_labels],
                                                digits=3, output_dict=True)
            print('Summary:\n', report)


            with open(os.path.join(self.save_folder_path, 'report_matrix.txt'), 'w') as f:
                f.write(report)

            # TODO -> extract this to function
            # self.export_to_latex(report_dict)

            with open(os.path.join(self.save_folder_path, 'stats.json'), 'w') as f:
                json.dump({'report': report_dict}, f, indent=1)

        df_results = pd.concat(listed_df)

        probability_columns = {
            self.gas_labels[i + 1][0]: [
                round(row[i], 6) if len(row) > 0 else 0 for row in df_results['probabilities']
            ]
            for i in range(len(self.gas_labels) - 1)
        }

        data_columns = {
            'y_hat': df_results['y_hat'],
            'y_test': df_results['y_test'],
            'states': [self.gas_labels[y][0] for y in df_results['y_test']],
            'sources': df_results['sources'],
            'timestamps': df_results['timestamps'],
            'air': df_results['air_probs']
        }
        data_columns.update(probability_columns)

        if 'save_report' in self.config and self.config['save_report'] == "Yes":
            self.make_test_report_by_results(pd.DataFrame(data_columns), no_quantization=self.no_quantization)

        table_columns = {
            'datetime': df_results['timestamps'],
            'label': [y if y != 'dry_air' else 'Air' for y in df_results['states']],
            'recognised': [self.gas_labels[y][0] if y != -1 else 'Unknown' for y in df_results['y_hat']],
            'air': df_results['air_probs']
        }
        table_columns.update(probability_columns)

        self.save_results(table_columns, data_columns)

        if self.staged_model.multi_model.n_components > 1:
            self.vis.plot_recognition_lda_results(self.staged_model.plot_dataframe, df_results['projections'], table_columns['recognised'], self.staged_model.unknown_threshold, self.save_folder_path)

    def export_to_latex(self, report_dict):

        with open(os.path.join(self.save_folder_path, 'report_matrix_latex.txt'), 'w') as f:
            report_df = pd.DataFrame(report_dict)

            report_df = report_df.drop(['accuracy'], axis=1)
            report_df = report_df.T
            report_df = report_df.drop(['support'], axis=1)

            # print(report_df)
            s = report_df.style

            s.format({
                "precision": '{:.3f}',
                "recall": '{:.3f}',
                "f1-score": '{:.3f}'
            })

            result = s.to_latex(clines="all;data", caption="Report matrix results.", convert_css=True)

            result = result.replace('{lrrr}', '{|l|r|r|r|} \cline{1-4}')
            result = result.replace('_4000_ppm', '')
            result = result.replace('begin{table}', r'begin{table}[!htbp] \centering \renewcommand{\arraystretch}{2}')  # ...
            result = result.replace('end{tabular}', r'end{tabular} \renewcommand{\arraystretch}{1}')

            f.write(result)

    # TODO
    def save_config(self):
        with open(os.path.join(self.save_folder_path, 'config.json'), 'w') as f:
            json.dump(self.config, f, indent=1)
        print(f'Config is saved in {self.save_folder_path}!')

    def show_config(self):
        print('Datasets:')
        for item in self.config['data']:
            print(colorama.Fore.BLUE + item)

        print('Train sources:')
        for item in self.train_sources:
            print(colorama.Fore.BLUE + item)

        print('Test sources:')
        for item in self.test_sources:
            print(colorama.Fore.BLUE + item)

        if 'gas_labels' in self.config:
            print('Gases to be processed:')
            print(colorama.Fore.GREEN + str(self.config['gas_labels']))
            # print('Columns to be used:')
            # print(colorama.Fore.BLUE + str(self.config['columns']))
            print('\nGas states column:')
            print(colorama.Fore.BLUE + str(self.gas_label_field))

        print('\nPipeline blocks:\n')

        if 'preprocessor' in self.config:
            print(' Preprocessing model chain:')
            print(colorama.Fore.MAGENTA + str(self.config['preprocessor']))
            print(' with params: ', self.config['preprocessor_params'], '\n')

        print(' Segmentation model:')
        print(colorama.Fore.MAGENTA + str(self.config['seg_model']))
        print(' with params: ', self.config['seg_model_params'], '\n')

        if 'feature_extractor' in self.config:
            print(' Feature extraction model:')
            print(colorama.Fore.MAGENTA + str(self.config['feature_extractor']))
            print(' with params: ', self.config['feature_extractor_params'], '\n')

        if 'model' in self.config:
            print(' Pipeline classification model:')
            print(colorama.Fore.MAGENTA + str(self.config['model']))
            print(' with params: ', self.config['model_params'])

        print('\n Settings:')

        if 'classification' in self.config:
            print(colorama.Fore.GREEN + 'Classification mode: ' + str(self.config['classification']))

        if 'no_quantization' in self.config:
            print(colorama.Fore.GREEN + "No quantization mode: On")

        look_up_status = 'Off'
        if 'generate_lookup' in self.config:
            look_up_status = 'On'

        print(colorama.Fore.GREEN + f'Lookup table option: {look_up_status}')

        if 'multistaged' in self.config:
            print('\n Multistaged mode settings:')
            print(colorama.Fore.MAGENTA + 'Multistaged model was built with params:')
            print(self.config['multistaged'])

        print(colorama.Style.RESET_ALL)
        # print('\n')
