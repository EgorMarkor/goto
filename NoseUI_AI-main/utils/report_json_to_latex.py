import json
import argparse
import os
import pandas as pd

parser = argparse.ArgumentParser()       
parser.add_argument('--file', default='stats.json')  
    
args = parser.parse_args()
data = None

with open(os.path.join(os.path.abspath(os.path.dirname(__file__)), args.file), 'r') as f:
    data = json.load(f)

report_dict = data["report"]

print(report_dict)
prefix = args.file.split('.')[0]

with open(os.path.join(os.path.abspath(os.path.dirname(__file__)), f'{prefix}_latex.txt'), 'w') as f:

    report_df = pd.DataFrame(report_dict)

    report_df = report_df.drop(['accuracy'], axis=1)    
    report_df = report_df.T
    report_df = report_df.drop(['support'], axis=1)
    
    print(report_df)
    
    #report_df.style.set_properties({'border': '2px black'})
    s = report_df.style

    s.format({
      "precision": '{:.3f}',
      "recall": '{:.3f}',
      "f1-score": '{:.3f}'
    })
    
    s.set_properties(**{})
    
    result = s.to_latex(clines="all;data", caption="Report matrix results.", convert_css=True)
 
    result = result.replace('{lrrr}', '{|l|r|r|r|} \cline{1-4}')
    result = result.replace('_4000_ppm', '')
    
    f.write(result)
            
            
