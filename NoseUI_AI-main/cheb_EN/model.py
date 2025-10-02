import numpy as np
import pandas as pd
import os
from copy import deepcopy

from pandas.util.version import Infinity
from sklearn.experimental import enable_hist_gradient_boosting
from sklearn.model_selection import train_test_split
from sklearn.discriminant_analysis import LinearDiscriminantAnalysis, QuadraticDiscriminantAnalysis
from sklearn.linear_model import LogisticRegression     
from sklearn.gaussian_process import GaussianProcessClassifier   
from sklearn.ensemble import GradientBoostingClassifier, RandomForestClassifier, HistGradientBoostingClassifier

import lightgbm as lgb
from lightgbm import LGBMClassifier
from catboost import CatBoostClassifier
from xgboost import XGBClassifier

from abc import ABC, abstractmethod

import itertools
import pickle
import re

class Model(ABC):
    @abstractmethod
    def train(self, X_train, y_train):
        return
    
    @abstractmethod
    def test(self, X_test, y_test):
        return
    
    @abstractmethod
    def evaluate(self, X):
        return
        
    @abstractmethod
    def save(self):
        return
        
class BasicLDAModel:
    def __init__(self, n_components=2):
        self.n_components = n_components # for transform only
        self.trained = False
        self.clf = LinearDiscriminantAnalysis(n_components=self.n_components)

        self.x_low_dim = None
        self.prob = None
            
    def train(self, x_train, y_train):
        self.clf.fit(x_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                
    def transform(self, x):
        return self.clf.transform(x)
        
    def evaluate(self, x):
        self.x_low_dim = self.clf.transform(x)
        self.prob = self.clf.predict_proba(x)
        return self.clf.predict(x)

    def get_probabilities(self, x):
        self.prob = self.clf.predict_proba(x)
        return self.prob

    def save(self):
        # TODO
        print('Save model in file.')
    
    def save_projected(self, X_train, y_train, X_test, y_test, train_source_labels, test_source_labels, save_folder_path):
    
        X_train_proj = self.transform(X_train)
        X_test_proj = self.transform(X_test)
        #print(X_train_proj.shape, X_test_proj.shape)
                        
        lda_results_df = pd.DataFrame(np.concatenate((X_train_proj, X_test_proj), axis=0), columns=['x1', 'x2'])
        lda_results_df['true_label'] = np.concatenate((y_train, y_test), axis=0)            

        train_class = self.evaluate(X_train)            
        test_class = self.evaluate(X_test)
            
        lda_results_df['class_label'] = np.concatenate((train_class, test_class), axis=0)    
            
        f1, f2 = np.zeros_like(y_train), np.zeros_like(y_test)           
        lda_results_df['data_type'] = np.concatenate((f1, f2 + 1), axis=0) 
                        
        lda_results_df['source'] = train_source_labels + test_source_labels
        lda_results_df.to_csv(os.path.join(save_folder_path, 'lda_results.csv'), index=False)


class BasicGPCModel:
    def __init__(self):
        self.trained = False
        self.clf = GaussianProcessClassifier()

    def train(self, X_train, y_train):
        self.clf.fit(X_train, y_train)
        self.trained = True
        print("Train model.")

    def evaluate(self, X, prob=False):
        return self.clf.predict_proba(X) if prob else self.clf.predict(X)


    def save(self):
        # TODO
        print('Save model in file.')


class CombinedLDAGPModel:
    def __init__(self, n_components=2, unknown_threshold=0.01):
        self.n_components = n_components  # for transform only
        self.unknown_threshold = unknown_threshold
        self.lda_clf = LinearDiscriminantAnalysis(n_components=self.n_components)
        self.gp_clf = GaussianProcessClassifier()

        self.x_low_dim = None
        self.prob = None

    def train(self, x_train, y_train):
        self.lda_clf.fit(x_train, y_train)
        x_train_low_dim = self.lda_clf.transform(x_train)
        self.gp_clf.fit(x_train_low_dim, y_train)


    def transform(self, x):
        return self.lda_clf.transform(x)


    def evaluate(self, x):
        self.x_low_dim = self.lda_clf.transform(x)
        self.prob = self.gp_clf.predict_proba(self.x_low_dim)
        valid = [(p, i) for i, p in enumerate(self.prob[0]) if p > self.unknown_threshold]
        if valid:
            return [self.gp_clf.classes_[max(valid)[1]]]

        return [-1]

    def get_probabilities(self, x):
        self.x_low_dim = self.lda_clf.transform(x)
        self.prob = self.gp_clf.predict_proba(self.x_low_dim)
        return self.prob

    def set_unknown_threshold(self, unknown_threshold):
        self.unknown_threshold = unknown_threshold


class BasicQDAModel:
    def __init__(self):
        self.trained = False
        self.clf = QuadraticDiscriminantAnalysis()
            
    def train(self, X_train, y_train):              
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 
    
    def save(self):
        pass
        
class LogisticRegressionModel:
    def __init__(self):
        self.trained = False
        self.clf = LogisticRegression()
            
    def train(self, X_train, y_train):              
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 

    def save(self):
        pass

class GradientBoostingModel:    
    def __init__(self, n_estimators = 100, max_depth = 3):
        self.trained = False       
        self.n_estimators = n_estimators
        self.max_depth = max_depth
        
        self.clf = GradientBoostingClassifier(n_estimators = self.n_estimators,
                                              learning_rate = 1.0,
                                              max_depth = self.max_depth,
                                              random_state = 0
                                              )
            
    def train(self, X_train, y_train):              
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 
                
    def save(self):
        pass

class RandomForestModel:
    def __init__(self, n_estimators = 250, max_depth = 7):
        self.trained = False       
        self.n_estimators = n_estimators
        self.max_depth = max_depth
        
        self.clf = RandomForestClassifier(n_estimators = self.n_estimators, max_depth = self.max_depth)
            
    def train(self, X_train, y_train):              
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 
                
    def save(self):
        pass
        
       
class LightGBMClassifierModel:
    def __init__(self):
        self.trained = False
        # TODO: find n_jobs param everywhere
        self.clf = LGBMClassifier(n_jobs=4) #, tree_method="gpu_hist")
            
    def train(self, X_train, y_train):             
        # learning_rate = 0.01, num_iterations = 500 example 
        #callbacks = [lgb.early_stopping(10, verbose=0), lgb.log_evaluation(period=0)]
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    # no predict_proba()
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict(X) 
                
    def save(self):
        pass


class CatBoostClassifierModel:
    def __init__(self, iterations=200, learning_rate=1, depth=7):
        self.trained = False
        
        self.iterations = iterations
        self.learning_rate = learning_rate
        self.depth = depth
                
        self.clf = CatBoostClassifier(
                           iterations=self.iterations,
                           learning_rate=self.learning_rate,
                           depth=self.depth,
                           loss_function='MultiClass'
                   )
            
    def train(self, X_train, y_train):              
        self.clf.fit(X_train, y_train) # , silent=True)
        self.trained = True        
        print('Train model.')
                        
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 
                
    def save(self):
        pass


class XGBoostClassifierModel:
    def __init__(self, n_estimators=200, max_depth=7, prob_threshold=0.5):
        self.trained = False
        self.clf = XGBClassifier(n_jobs=4, n_estimators=200, max_depth=max_depth) #, device='gpu')
        self.prob_threshold = prob_threshold
            
    def train(self, X_train, y_train):             
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
                
        print('Train model.')
                        
    def evaluate(self, X):
        #print('Save results in file.')
        p = self.clf.predict_proba(X)
        if p.shape[1] == 2: # binary
            #print(f'prob_threshold option is used with value {self.prob_threshold}.')
            return np.array([1 if item > self.prob_threshold else 0 for item in list(p[:, 1])])
        else:
            return self.clf.predict(X)

    def get_probabilities(self, x):
        return self.clf.predict_proba(x)

    def save(self):
        pass

# TODO: seems deprecated
class HGBClassifierModel:
    def __init__(self):
        self.trained = False
        self.clf = HistGradientBoostingClassifier()
            
    def train(self, X_train, y_train):             
        self.clf.fit(X_train, y_train) # (X, y)
        self.trained = True
        
        print('Train model.')
                        
    # no predict_proba()
    def evaluate(self, X, prob=False):
        #print('Save results in file.')
        return self.clf.predict_proba(X) if prob else self.clf.predict(X) 
                
    def save(self):
        pass
                          
                                        
class BasicStagedModel:
    def __init__(self,
                 binary_model_path,
                 multi_model_path,
                 gas_codes,
                 gas_decoder,
                 gas_label_field='Gas name',
                 window_air = 75,
                 threshold = 3,
                 window_gas_l = 20,
                 window_gas_r = 5,
                 unknown_threshold = None
                 ):
        self.binary_model_path = binary_model_path 
        self.multi_model_path = multi_model_path
        
        self.multi_model = None
        self.gas_decoder = gas_decoder
        self.gas_codes = gas_codes
        
        with open(self.binary_model_path, 'rb') as f_model:
            data = pickle.load(f_model)
            self.feature_extractor = data['feature_extractor']
            self.binary_model = data['model']
        
        with open(self.multi_model_path, 'rb') as f_model:
            data = pickle.load(f_model)
            self.multi_model = data['model']
            self.columns = data['feature_extractor'].columns
            self.plot_dataframe = data['plot_dataframe']

        self.gas_label_field = gas_label_field
        self.window_air = window_air
        self.threshold = threshold
        self.unknown_threshold = unknown_threshold
        if self.unknown_threshold is not None:
            minimum_unknown_threshold = (1.0 / (len(gas_decoder) - 1))
            if minimum_unknown_threshold > self.unknown_threshold:
                print(f"unknown_threshold was too low. Adjusted from {self.unknown_threshold:.4f} to {minimum_unknown_threshold:.4f}.\n")
                self.unknown_threshold = minimum_unknown_threshold
            else:
                print(f"unknown_threshold is valid: {self.unknown_threshold:.4f}.\n")

            self.multi_model.set_unknown_threshold(self.unknown_threshold)

        #self.left_offset_only = left_offset_only
        self.window_gas_l = window_gas_l
        self.window_gas_r = window_gas_r
        print('BasicStagedModel was created.')

        
    def classify(self, data_seg):
        data_feat = self.feature_extractor.extract(data_seg)
        
        states_col = list(data_feat['label'])
        timest_col = list(data_feat['timestamp'])
        source_col = list(data_feat['source'])
        
        tests = data_feat.drop(['label', 'source', 'timestamp'], axis=1).values
        
        #classified = self.binary_model.evaluate(tests)
        binary_labels = self.binary_model.evaluate(tests)
        air_probs = self.binary_model.get_probabilities(tests)[self.window_air:len(binary_labels) - self.window_gas_r, 0]
        #[0 if item == 'air' else 1 for item in data_feat['label'].values.tolist()]
        #print(len(binary_labels), len(list(classified)))
        
        rebuild_data, true_labels = [], []
         
        for df in data_seg:            
            window_states = list(df[self.gas_label_field])

            for state in window_states:
                if not state in self.gas_codes:
                    self.gas_codes[state] = -1

            rebuild_data.append(df.iloc[-1])
            true_labels.append(self.gas_codes[df[self.gas_label_field].iloc[-1]])

        # it is rebuild dataframe from last rows of acceptable windows
        # that is not effective :(
        rebuild_data = pd.DataFrame(rebuild_data)
                
        pure_air_template = [0] * self.window_air        
        start_index_air = 0

        events, class_labels, probabilities, projections = [], [], [], []
        
        # ......x.x.xxx.x.xxx
        # ......data.........
        # ......^^^^^^^^.....
        # ......window_gas...
        # ^^^^^^.............
        # window_air.........
                
        for idx in range(self.window_air, len(binary_labels) - self.window_gas_r):
            # pay attention: mex conditions
            if (binary_labels[idx - self.window_air: idx] == pure_air_template).all(): 
                start_index_air = idx - self.window_air # update baseline

            if binary_labels[idx] == 1 or (binary_labels[idx-1] == 1 and binary_labels[idx+1] == 1): 
            # that is gas or potential gap in results                         
                gas_identified_indexes = []
                
                # 0, self.window_gas
                left_border = -self.window_gas_l
                right_border = self.window_gas_r
                                
                for test_offset in range(left_border, right_border):
                    if binary_labels[idx + test_offset] == 1: # and that is gas too
                        # pay attention on trick with indexes != real indexes in df
                        gas_identified_indexes.append(idx + test_offset)
                        
                df_air = rebuild_data[start_index_air:start_index_air + self.window_air].loc[:, self.columns].median()
                
                df_chosen = rebuild_data.iloc[gas_identified_indexes]
                df_gas = df_chosen.loc[:, self.columns].median()
                
                # MT: deprecated code
                # gas_event = {'detected_start': idx, 'median_delta': list(df_gas - df_air), 'gas_size': len(gas_identified_indexes)}                
                # events.append(gas_event)                              
                # features = gas_event['median_delta']

                code = self.multi_model.evaluate(np.array(list(df_gas - df_air)).reshape(1, -1))[0]

                #
                cnt, local_interval = 0, [-4, -3, -2, -1, 1, 2, 3, 4]
                for test_offset in local_interval:
                    if binary_labels[idx + test_offset] == 1:
                        cnt += 1 
                #
                #if len(gas_identified_indexes) >= self.threshold:
                if cnt >= self.threshold:
                    class_labels.append(code)
                    projections.append(self.multi_model.x_low_dim[0])
                    probabilities.append(self.multi_model.prob[0])
                else:
                    class_labels.append(0)
                    probabilities.append([])
                    projections.append([])
            else:
                class_labels.append(0)
                probabilities.append([])
                projections.append([])

        true_class_labels = true_labels[self.window_air:-self.window_gas_r] #
                        
        df_log = pd.DataFrame()
        
        df_log['states']     = states_col
        df_log['sources']    = source_col
        df_log['timestamps'] = timest_col
        
        length = len(df_log)
        #print(df_log.head())

        return true_class_labels, class_labels, probabilities, projections, air_probs, df_log.loc[self.window_air:length-self.window_gas_r-1]
        
    def save(self):
        pass
