from typing import List, Tuple, Optional, Iterable, Union, Dict, NamedTuple
from abc import ABC, abstractmethod
from copy import deepcopy

import os
import numpy as np
from scipy.optimize import curve_fit

import matplotlib.pyplot as plt
from cheb_EN.data_utils import _get_borders, _classify_binary, split_array

import pandas as pd
from sklearn import preprocessing
from scipy.stats import pearsonr

import pymannkendall as mk
import pickle as pkl
import re

from tqdm import tqdm

def gaussian(x, mu, sigma):
    return np.exp(-(x - mu)**2 / (2*sigma**2))/(np.sqrt(2*np.pi)*sigma)
    
class BaseExtractor:
    def __init__(self, selected_indexes, gas_codes, gas_label_field='Gas name'):
        self.results = []
        self.labels = []
        self.sources = []
                
        self.gas_label_field = gas_label_field
        self.gas_codes = gas_codes

        self.columns = [f'R {i}' for i in selected_indexes]
                
    def extract(self, data):
    
        self.results.clear()
        self.labels.clear()
        self.sources.clear()
        
        for df in data:
            r = split_array( list(df[self.gas_label_field]) )
            
            if len(r) != 2:
                print('BaseExtractor: len(r) != 2')

            l1, r1, l2, r2 = sum([list(item[0]) for item in r], []) # flatten list
                
            df_air = df[l1:r1].loc[:, self.columns].median()
            df_gas = df[l2:r2].loc[:, self.columns].median()
                
            self.results.append(list(df_gas - df_air))
            self.labels.append(r[1][1])
            self.sources.append(list(df['Source'])[0])
                     
        print('Extract features.')
        
        result = pd.DataFrame(self.results, columns = self.columns)
        result['label'] = self.labels
        result['source'] = self.sources
        # TODO: ...
        result['timestamp'] = -1
        
        return result #self.results, self.labels
        
class SelectiveWindowExtractor:
    def __init__(self, gas_codes,  selected_indexes=[32], features_to_compute=None, gas_label_field='Gas name', start_offset = 5):
        #self.columns = columns
        self.selected_indexes = selected_indexes
        
        self.results    = []
        self.labels     = []
        self.sources    = []
        self.timestamps = []
                
        self.gas_codes = gas_codes
        # feature constants
        
        #self.w_lengths = [5, 20, 50]        
        self.w_lengths = [150]
        self.w_local_lengths = [5]
        
        # only fast
        self.features_available = ['W_values', 'maxR_detrended', 'minR_detrended', 'ptp', 'mean_diff',
                                   'min_diff', 'max_diff', 'near_W_mean', 'cross_correlation', 'dR_prev',
                                   'kendall_score', 'normal_LL', 'elevation', 'dR_prev_p', 'signed_ptp']
        
        if features_to_compute is None:
            features_to_compute = []
            
        if features_to_compute == 'full':
            features_to_compute = self.features_available
                
        self.features_to_compute = features_to_compute                 
        self.correlation_pairs = [(32, 10)] #, (10, 3)]#, (10, 3), (32, 3)]
        
        # const
        self.W_big       = 200                
        self.W_small     = 15
        self.W_corr      = 50
        self.W_detrended = 50

        self.start_offset = start_offset
                            
        self.gas_label_field = gas_label_field
        
    def extract(self, data):
                
        self.results.clear()
        self.labels.clear()
        self.sources.clear()
        self.timestamps.clear()

        #print('Features to be computed: ', feature_names)

        feature_names_ordered = []
        for df in tqdm(data):
        
            #print(f'{cnt}/{len(data)}')
            #cnt += 1
                    
            # main simplification: narrow dataset to one decent sensor 
            window_labels = df[self.gas_label_field].tolist()               
            gas_label = window_labels[-1] # label of this window is last point
                    
            # filter_out = False
            # for item in df[self.gas_label_field].tolist():
            #     if not item in self.gas_codes:
            #         filter_out = True
            #         break
            #
            # if filter_out is True:
            #     continue
                
            feature_names_ordered = []
            features = []
                                                
            for idx in self.selected_indexes:                
                sample = df[f'R {idx}'].to_numpy() # get selected column as np.array
                
                if 'W_values' in self.features_to_compute:
                    for window_L in self.w_lengths:
                        if window_L <= sample.shape[0]:
                            val = sample[-1]
                            features.append((val - np.mean(sample[-window_L:]))) # detrended values with different window lengths
                            feature_names_ordered.append(f'W_values_{window_L}_R{idx}') # :(                        
                            # TODO: think about edge cases (include endpoints or not and so on)             
                    
                for name in self.features_to_compute:
                        
                    if name == 'maxR_detrended':                                              
                        detrended_W = []
                        mean_val = np.mean(sample[-self.W_big:])

                        features.append(np.max(np.array(sample[-self.W_detrended:] - mean_val)))                        
                        feature_names_ordered.append(f'maxR_detrended_R{idx}')
                        
                    if name == 'minR_detrended':                                                
                        detrended_W = []
                        mean_val = np.mean(sample[-self.W_big:])

                        features.append(np.min(np.array(sample[-self.W_detrended:] - mean_val)))
                        feature_names_ordered.append(f'minR_detrended_R{idx}')
                         
                    if name == 'ptp':
                        features.append(np.max(sample[-self.W_small:]) - np.min(sample[-self.W_small:])) # [:]?
                        feature_names_ordered.append(f'ptp_R{idx}')

                    if name == 'signed_ptp':
                        window=sample[-self.W_small:]
                        argmin_R, argmax_R = window.argmin(), window.argmax()
                        min_R, max_R = window[argmin_R], window[argmax_R]
                        features.append((max_R - min_R) * np.sign(argmax_R - argmin_R))
                        feature_names_ordered.append(f'signed_ptp_R{idx}')
                        
                    if name == 'mean_diff':
                        for window_L in self.w_local_lengths:
                            features.append(np.mean(np.diff(sample[-window_L:])))
                            feature_names_ordered.append(f'mean_diff_{window_L}_R{idx}')
                        
                    if name == 'min_diff':
                        features.append(np.min(np.diff(sample[-self.W_small:])))
                        feature_names_ordered.append(f'min_diff_R{idx}')
                        
                    if name == 'max_diff':
                        features.append(np.max(np.diff(sample[-self.W_small:])))
                        feature_names_ordered.append(f'max_diff_R{idx}')
                    
                    # slow                    
                    if name == 'kendall_score':
                        kendall_test = mk.original_test(sample[-self.W_small:])
                        kendall_score = kendall_test.s #1.0 if kendall_test.h else -1.0
                        features.append(kendall_score) 
                        feature_names_ordered.append(f'kendall_score_R{idx}')

                        
                    if name == 'near_W_mean': 
                        features.append(np.mean(sample[-self.W_small:]))
                        feature_names_ordered.append(f'near_W_mean_R{idx}')
                    
                    if name == 'normal_LL':
                        W_LL = 50                        
                        mu = np.mean(sample[-W_LL:])
                        std = np.std(sample[-W_LL:])
                        
                        LL = 0.0                        
                        for k in range(1, W_LL+1):
                            LL += np.log(gaussian(sample[-k], mu, std))
                        
                        features.append(LL)
                        feature_names_ordered.append(f'normal_LL_R{idx}')          
                    
                    # small range features
                    if name == 'dR_prev':
                        features.append(sample[-1] - sample[-2])
                        feature_names_ordered.append(f'dR_prev_R{idx}')
                        
                    # experimental
                    if name == 'dR_prev_p':
                        features.append(sample[-2] - sample[-3])
                        feature_names_ordered.append(f'dR_prev_p_R{idx}')
                        

                    if name == 'elevation':
                        w = sample[-10:]
                        x = np.linspace(-1, 1, w.size)
                        m, b = np.polyfit(x[:-1], w[:-1], 1)
                        r = w[:-1] - m * x[:-1] - b
                        std = np.std(r)
                        filter_r = (r < 2.5 * std) & (r > -2.5 * std)
                        if filter_r.sum() < 2:
                            elev = w[-1] - (m * 1.0 + b)
                        else:
                            m1, b1 = np.polyfit(x[:-1][filter_r], w[:-1][filter_r], 1)
                            elev = w[-1] - (m1 * 1.0 + b1)
                        
                        features.append(elev)
                        feature_names_ordered.append(f'elevation_R{idx}')
                        
            # R_index-independent    
            for name in self.features_to_compute:
                if name == 'cross_correlation':
                
                    for j in range(0, len(self.correlation_pairs)):
                        pair = self.correlation_pairs[j]
                        
                        sample_X = df[f'R {pair[0]}'].to_numpy()
                        sample_Y = df[f'R {pair[1]}'].to_numpy() 
                        
                        features.append(pearsonr(sample_X[-self.W_corr:], sample_Y[-self.W_corr:])[0])
                        feature_names_ordered.append(f'cross_correlation_{j}')
                      
            self.results.append( features )
            self.labels.append(  gas_label )
            self.sources.append( list(df['Source'])[-1] ) # [0] (as it was) actually is correct, but kind of misleading
            self.timestamps.append( list(df['Sys time'])[-1] )
            
        print('Feature dimension: ', len(feature_names_ordered))
        print('Features have been extracted.')
        
        result = pd.DataFrame(self.results, columns = feature_names_ordered)
        result['label'] = self.labels
        result['source'] = self.sources
        result['timestamp'] = self.timestamps
            
        return result
        
    def log(self, save_folder_path): 
        pass
        
                
class TimeseriesWindowExtractor:
    def __init__(self, columns, gas_codes, selected_index=32, gas_label_field='Gas name', normalize=True):
        self.columns = columns
        self.selected_index = selected_index
        
        self.results = []
        self.labels = []
        self.sources = []
                
        self.gas_label_field = gas_label_field
        self.gas_codes = gas_codes
        
        self.normalize = normalize
        
    def extract(self, data):
                
        self.results.clear()
        self.labels.clear()
        self.sources.clear()
        
        for df in tqdm(data):
            window_labels = df[self.gas_label_field].tolist()               
            gas_label = window_labels[-1] # label of this window is last point
            
            filter_out = False
            for item in df[self.gas_label_field].tolist():
                if not item in self.gas_codes:
                    filter_out = True

            if filter_out is True:
                continue
                
            x_np = df[f'R {self.selected_index}'].to_numpy()
                     
            if self.normalize:
                delta = np.amax(x_np) - np.amin(x_np)
                m = np.mean(x_np)
                x_np = (x_np - m)/delta
                               
            self.results.append( x_np )
            self.labels.append(  gas_label )
            self.sources.append( list(df['Source'])[0] )
         
        print('Features have been extracted.')
        
        result = pd.DataFrame(self.results, columns = [t for t in range(0, len(data[0]))])
        result['label'] = self.labels
        result['source'] = self.sources
        
        return result
        
    def log(self, save_folder_path): 
        pass        
                   
class LookUpTableExtractor:
    def __init__(self, selected_indexes, features_to_compute=None, lookup_table_path='',
                 gas_label_field='Gas name', **kwargs):
        #self.columns = columns
        self.selected_indexes = selected_indexes
        self.features_to_compute = features_to_compute
        
        self.lookup_table_path = lookup_table_path
        
        print('LookUpTableExtractor, selected indexes: ', selected_indexes)

        """
        lookup_table_path --- путь до csv таблицы, которую создают заранее
        selected_indexes: List[int] --- номера сенсоров
        features_to_compute: List[str] --- названия фич, которые нужно сосчитать
        
        :returns: DataFrame ptp_2, ptp_3

        """
        
        self.results = []
        self.labels = []
        self.sources = []
                        
        self.init = False
        
    def load_data(self):
        print('Start reading the table.')
        self.data_f = pd.read_csv(self.lookup_table_path)
        print('Finish reading the table.')
        
        self.init = True 
    
    def extract(self, data=None):
                
        self.results.clear()
        self.labels.clear()
        self.sources.clear()
        
        if self.init is False:
            self.load_data() 
        
        filtered_cols = ['label', 'source', 'timestamp']
        
        for col in self.data_f.columns:        
            coincidence = False 
        
            for feat in self.features_to_compute:
               if col.startswith(feat):
                   coincidence = True
                   break
                   
            if coincidence:
                filtered_cols.append(col)
                
        #print('After filtered by name:', filtered_cols)
        
        result = self.data_f[filtered_cols]
        
        # then follows indexing:
        columns      = set(result.columns)        
        indexed_only = set(result.filter(regex=(".*_R\d+")).columns)   
        
        not_indexed  = columns.difference(indexed_only)
          
        result_indexed = deepcopy(result[list(indexed_only)])
        result_not_indexed =  deepcopy(result[list(not_indexed)])
        
        # filtering        
        for indexed_column in list(indexed_only): 
            #extract
            pattern, idx = re.compile(r".*_R(\d+)"), -1        
            match = pattern.search(indexed_column)          
            if match is not None:
                idx = int(match.groups("0")[0])
            #            
            if idx not in self.selected_indexes:
                result_indexed.drop( columns=[indexed_column], inplace=True)
                
        result = pd.concat([result_not_indexed, result_indexed], axis=1)
        
        return result

