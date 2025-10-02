import os
from collections import defaultdict
import pandas as pd
import numpy as np
import itertools

from cheb_EN.data_utils import split_array

from datetime import datetime


class BaseSegModel:
    def __init__(self, gas_label_field='Gas name'):
        self.segments = []
        self.gas_label_field = gas_label_field
        
    def run(self, data, gas_codes):
        self.segments.clear()
        print('\nSegmentation started.')
        for df in data:                 
            result = split_array(list(df[self.gas_label_field])) #[((x1, y1), gas_1), ...]
            for i in range(0, len(result)):
                if result[i][1] in gas_codes and gas_codes[result[i][1]] != 0:
                    start, finish = result[i-1][0][0], result[i][0][1] # [ dry-air + gas ]
                    self.segments.append( df[start:finish] ) 
        print('Segmentation finished.')       
        return self.segments
                
class WindowSegModel:
    def __init__(self, W, gas_label_field):
        self.segments = []
        self.W = W
        self.gas_label_field = gas_label_field
        
    def run(self, data, gas_codes): # gas_codes ignored
        self.segments.clear()
        
        #print(f'WindowSegModel: {self.W}')   
        print('\nSegmentation started.')
        
        for df in data:
            L = len(df)
            
            for i in range(0, L-self.W):
                # somehow it's length of W
                df_window = df.loc[i:i+self.W-1]
                
                if df_window.isna().any(axis=None):
                    continue
                                    
                self.segments.append( df_window ) # window of length W 
                
        print('Segmentation finished.\n')       
        return self.segments
