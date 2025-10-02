from sklearn.cluster import KMeans
import json
import argparse
import os
from collections import defaultdict
import pandas as pd
import numpy as np
import itertools
from statistics import mode

# split to baseline and signal
#bbbSSSbbbSSSbbbSSbb
#   e     e     e
#   [    ][    ][   ]

def _get_borders(labels):  
    events, borders = [], []

    for i in range(1, len(labels)):
        if not labels[i-1] and labels[i]:
            events.append(i)
    events.append(len(labels))

    for i in range(0, len(events)-1):
        borders.append((events[i], events[i+1])) # [l, r)
        
    return borders
    
def _classify_binary(x):
    x = np.array(x).reshape(-1, 1)
    kmeans = KMeans(n_clusters=2, random_state=0).fit(x)
    return np.array(kmeans.labels_, dtype=bool)
    
def split_array(values):
    result = []
    for key, group in itertools.groupby(range(len(values)), values.__getitem__):
        indices = list(group)
        result.append(((indices[0], indices[-1]), key))
    return result
      
def compressed_states(states):
    compressed, prefix = [], 8
    current_state, counter = states[0], 1
                
    for i in range(1, len(states)):
                    
        if states[i] != current_state:
            compressed.append(f'{current_state[:prefix]}_{counter}')
            current_state = states[i]
    
        else:
            counter += 1
                                               
    return compressed
                
class WindowMarker:
    def __init__(self, mode):
        self.mode = mode # majority, exact?, threshold etc.
        self.marks = []
        self.W = None #?
     
    def run(self, data): # gasnames ignored
        self.marks.clear()
        
        print(f'WindowMarker:')   
        
        for df in data:                 
            states = list(df['Gas name'])
            
            if self.mode == 'majority': 
                self.marks.append(mode(states))
            
        print('Markers were build.')       
        return self.marks 
        
