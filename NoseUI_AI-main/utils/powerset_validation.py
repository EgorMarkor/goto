import json
import argparse
import os
import re
import sys

from collections import defaultdict
import pandas as pd
import numpy as np

import itertools
from datetime import datetime

import pickle
import colorama

def show_top_N(list_res, N, sort='macro_avg_sum', label=''):
    #sorted_by_recall = sorted(list_res, key=lambda d: d['report']['gas']['recall'])
    #sorted_by_precision = sorted(list_res, key=lambda d: d['report']['gas']['precision'])
    sorted_multi = []
    print(sort)
    
    if sort == 'binary_pr_sum':
        sorted_multi = sorted(list_res, key=lambda d: d['report']['gas']['precision'] + d['report']['gas']['recall'])
    elif sort == 'binary_r':
        sorted_multi = sorted(list_res, key=lambda d: d['report']['gas']['recall'])
    elif sort == 'macro_avg_sum':
        sorted_multi = sorted(list_res, key=lambda d: d['report']['macro avg']['precision'] + d['report']['macro avg']['recall'])
    elif sort == 'macro_avg_recall':
        sorted_multi = sorted(list_res, key=lambda d: d['report']['macro avg']['recall'])
            
    print(f'Top{N}:\n')
    
    combs = []
    
    for i in range(1, min(N+1, len(list_res)+1)):
        item = sorted_multi[-i]
        
        if sort in ['binary_pr_sum', 'binary_r']:
            print(colorama.Fore.GREEN + '\nPrecision:', item['report']['gas']['precision'])
            print(colorama.Fore.BLUE + 'Recall:', item['report']['gas']['recall'])        
        else:
            print(colorama.Fore.GREEN + '\nPrecision:', item['report']['macro avg']['precision'])
            print(colorama.Fore.BLUE + 'Recall:', item['report']['macro avg']['recall'])
        
        print(colorama.Style.RESET_ALL)
        
        print(item)
        
        combs.append(item['comb'])

    
    with open(f'top_{N}_PV_{label}.txt', 'w') as f:
        json.dump(combs, f, indent=1)
        
if __name__ == '__main__':
    parser = argparse.ArgumentParser()       
    
    parser.add_argument('--path')  
    parser.add_argument('--sort')
    parser.add_argument('--size_groups')
    parser.add_argument('--top')
    parser.add_argument('--label')
    
    args = parser.parse_args()
        
    res = {}
    with open(args.path, 'r') as f:
        res = json.load(f)
        
    list_res, top = res['powerset_validation'], int(args.top)
    
    show_top_N(list_res, top, args.sort, args.label)
    
    if 'f_list' in list_res[0] and args.size_groups == 'show':
    
        print('In groups by size:\n')
    
        groups = defaultdict(list)
    
        for item in list_res:
            groups[len(item['f_list'])].append(item)
            
        sizes = sorted(list(groups.keys()))
        
        for k in sizes:
            print(f'Size {k}')    
            show_top_N(groups[k], top, label=f'{args.label}_{k}')
            
            
