import json
import argparse
import locale
import pickle
import os
import re
import sys
import colorama
import warnings
from pathlib import Path

warnings.filterwarnings("ignore") 
# e.g.: \t+ regex in DataLoader, library versions mismatch, future warnings, ...
    
from cheb_EN.manager import ENosePipelineManager

if __name__ == '__main__':

    parser = argparse.ArgumentParser()
    parser.add_argument('--config', required=True)
    parser.add_argument('--label', required=True)
    
    args = parser.parse_args()
    
    config = {}
    with open(args.config, 'r', encoding='utf-8') as f:
        config = json.load(f)
        
    colorama.init(autoreset=True)
    
    pipeline = ENosePipelineManager(config, label=args.label)

    if 'parameters_optimization' not in config:
        pipeline.show_config()        
    if 'multistaged' in config:
        pipeline.run_staged_experiment()
    elif 'singlestaged' in config:
        pipeline.run_singlestaged()
    elif 'parameters_optimization' in config:
        pipeline.run_parameters_optimization()
    elif 'correlation_research' in config:
        pipeline.run_correlation_research()
    else:
        pipeline.run()
        
        
