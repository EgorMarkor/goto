import pandas as pd
from tqdm import tqdm

from copy import deepcopy

class SubMovingAveragePreprocessor:    
    def __init__(self, window_size=200, columns=['R 32']):
        self.window_size = window_size
        # TODO
        self.columns = ["R 1" , "R 2" , "R 3" , "R 4" , "R 5" , "R 6" , "R 7" , "R 8" , "R 9" , "R 10",
               "R 11", "R 12", "R 13", "R 14", "R 15", "R 16", "R 17", "R 18", "R 19", "R 20",
               "R 21", "R 22", "R 23", "R 24", "R 25", "R 26", "R 27", "R 28", "R 29", "R 30",
               "R 31", "R 32", "R 33", "R 34", "R 35", "R 36", "R 37", "R 38"]
        
        self.data = None
    
    def run(self, data):
        print('SubMovingAveragePreprocessor')
        
        for i in range(0, len(data)):
            for col in self.columns:
                data[i][col] = data[i][col] - data[i][col].rolling(self.window_size).mean()
        self.data = data
        return data
      
class LowPassPreprocessor:
    def __init__(self):
        pass
    
    def run(self, data):
        result = []
        for df in data:
            result.append(low_pass_outliers_filter(df, inplace=False))
        print('Preprocess data.')
        return result

class LongFirstRowPreprocessor:
    def __init__(self, n_duplicates=150):
        self.n_duplicates = n_duplicates
    
    def run(self, data):
        print('Data preprocessing started.')
        result = []
        for df in data:
            first_row = deepcopy(df.loc[0:0])
            n_first_rows = pd.concat([first_row] * self.n_duplicates)
            
            df_tmp = pd.concat([n_first_rows, deepcopy(df)])
            df_tmp = df_tmp.reset_index(drop=True)
            result.append(df_tmp)
        
        print('Data preprocessing finished.')
        return result
        
        
