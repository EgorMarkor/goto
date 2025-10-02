import json
import argparse
import os
from collections import defaultdict
import pandas as pd
import numpy as np
import itertools

'''
Data stored in self.data[directory_name][R/Meteo/R_path/Meteo_path]
'''
class ENoseDatasetLoader:
    def __init__(self):
        self.data = defaultdict(dict)
    
    '''
    This is method part of the chain in pipeline
    Returns list of pd.Dataframe's 
    Corresponding to R(t) in every dir from List of dirs
    '''
    def run(self, dirs):
        self.data = defaultdict(dict)                
        data_frames = []        
        print('DataLoader started.')
                
        for directory in dirs:
            for f in os.listdir(directory):
                if f.endswith('.srs'):
                    srs_file_path = os.path.join(directory, f)
                    
                    if 'R(t)' in f:
                       df = pd.read_csv(srs_file_path, sep='\t+', skiprows=6)
                       df['Source'] = directory
                       self.data[directory]['R'] = df
                       
                       self.data[directory]['R_path'] = srs_file_path
                    elif 'Meteo' in f: 
                       df = pd.read_csv(srs_file_path, sep='\t+')                      
                       self.data[directory]['Meteo'] = df
                       self.data[directory]['Meteo_path'] = srs_file_path
                    else:
                       df = pd.read_csv(srs_file_path, sep='\t+')
                       df['Source'] = directory
                       self.data[directory]['R'] = df
                
        for k in self.data.keys():
            data_frames.append(self.data[k]['R'])
        
        print('DataLoader finished.\n')
        return data_frames
        
        
