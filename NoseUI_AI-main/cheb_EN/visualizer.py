import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
import matplotlib.patches as mpl_patches 
import matplotlib.backends.backend_svg

import seaborn as sns

import pandas as pd
import numpy as np
from sklearn import preprocessing
import os
import re

class ENoseVisualizer:
    def __init__( 
              self,
              config, 
              gas_labels,    
              save_folder_path = ''
              ):
        
        self.config = config
        self.gas_labels = gas_labels

        # TODO: not sure this is the best way
        self.gas_numbers = dict()
        i = 0
        for gl in self.gas_labels:
            for label in gl[1]:
                if i > 0:
                    self.gas_numbers[label] = i
                i += 1
        
        self.colors = ['cornflowerblue','lightskyblue','mediumpurple','teal','palegreen', 'whitesmoke']
        # ['grey', 'dodgerblue', 'purple', 'teal', 'green', 'blue']
        self.save_folder_path = save_folder_path
        
    def compute_partition(self, labels):
        last_entries = [[i, None] for i in range(len(self.gas_labels))]
        
        for idx in range(0, len(labels)):
            # skip number 0 because it is air
            if labels[idx] > 0:
                last_entries[labels[idx]][1] = idx

        last_entries = list(filter(lambda x: x[1] is not None, last_entries))
        last_entries.sort(key=lambda x: x[1])
        # the last one will be replaced with len(labels)
        partition = [le[1] for le in last_entries[:-1]] 
        offset = 50

        for i in range(1, len(partition)-1):
            partition[i] += offset

        partition.append(len(labels))
        
        gas_numbers = [le[0] for le in last_entries]
                        
        return partition, gas_numbers
        
    def plot_classification_report(
         self, 
         data_partition,
         class_mode,
         label,
         figsize=(12,5),
         part_names=None,
         timestamps=None,
         save_folder_path='',
         save_in_svg = False,
         no_quantization = False
        ):
        
        colors = ['whitesmoke', 'cornflowerblue','lightskyblue','mediumpurple','teal'         ,'palegreen',
                  'lightgray',  'royalblue'     ,'deepskyblue' ,'indigo'      ,'darkslategrey','green'       ]
                                  
        if class_mode == 'binary':
            colors = ['lightgray', 'cornflowerblue', 'gray', 'royalblue']          
                                
        cmap = ListedColormap(colors)    
        
        parts = len(data_partition)
        
        fm = 2
        
        fig, ax = plt.subplots(parts, 1, figsize=(12*fm, (parts+1)*fm) )
        fig.suptitle(label, fontsize=15)
        
        if parts == 1:
            ax = [ax]
            
        for i in range(0, parts):    
            #ax[i].set_axis_off() 
            ax[i].get_yaxis().set_visible(False)
            
            if no_quantization is False:
                ax[i].pcolor(data_partition[i], edgecolors='k', linewidths = 0.03, cmap=cmap, vmin=0, vmax=len(colors)-1)#'Blues')
            else:
                ax[i].pcolor(data_partition[i], edgecolors='k', linewidths = 0.03, cmap='Blues')
            
            if not timestamps is None: 
                step = 500
                
                filtered_timestamps = list(timestamps[i])[::step]
                filtered_range      = list(range(0, len(timestamps[i]), step))
                
                #print(filtered_range)
                #print(filtered_timestamps)
                
                ax[i].set_xticks(filtered_range)
                ax[i].set_xticklabels(filtered_timestamps)
                ax[i].set_title( part_names[i] ) # part_names[i].split('_')[0]
                ax[i].tick_params(axis='both', which='major', labelsize=10)
            
        patch_list = []
         
        for i in range(len(self.gas_labels)):
            patch_list.append(mpl_patches.Patch(color=self.colors[i], label=self.gas_labels[i][0]))
                  
        ax[0].legend(loc='center left', handles = patch_list, bbox_to_anchor=(1.025, 1))
            
        plt.tight_layout()
        
        if save_in_svg:
            plt.savefig(os.path.join(save_folder_path, f'report_{class_mode}_{label}.svg'), facecolor='white', transparent=False, format="svg")
        else:
            plt.savefig(os.path.join(save_folder_path, f'report_{class_mode}_{label}.png'), facecolor='white', transparent=False, dpi=700)

    def plot_lda_results(self, plot_dataframe, save_folder_path):
        size = 25
        has_z = 'z' in plot_dataframe.columns

        if has_z:
            projections = [
                ('x', 'y', 'LDA_1 vs LDA_2', 'lda_xy.svg'),
                ('x', 'z', 'LDA_1 vs LDA_3', 'lda_xz.svg'),
                ('y', 'z', 'LDA_2 vs LDA_3', 'lda_yz.svg')
            ]

            for x_col, y_col, title, filename in projections:
                fig, ax = plt.subplots()
                ax.grid(True)
                for i, (label, dff) in enumerate(plot_dataframe.groupby('label')):
                    ax.scatter(dff[x_col], dff[y_col], label=label, marker='o',
                               color=self.colors[i], s=size, linewidth=0.25,
                               edgecolor='black', zorder=10)
                ax.legend()
                ax.set_xlabel(x_col.upper())
                ax.set_ylabel(y_col.upper())
                ax.set_title(title)
                plt.savefig(os.path.join(save_folder_path, filename),
                            facecolor='white', transparent=False, dpi=150,
                            bbox_inches='tight')
                plt.close()

            # 3D-график
            fig = plt.figure()
            ax = fig.add_subplot(111, projection='3d')
            for i, (label, dff) in enumerate(plot_dataframe.groupby('label')):
                ax.scatter(dff['x'], dff['y'], dff['z'], label=label, marker='o',
                           color=self.colors[i], s=size, linewidth=0.25,
                           edgecolor='black', depthshade=True)
            ax.set_xlabel('LDA_1')
            ax.set_ylabel('LDA_2')
            ax.set_zlabel('LDA_3')
            ax.legend()
            plt.title('3D LDA Projection')
            plt.savefig(os.path.join(save_folder_path, 'lda_3d.svg'),
                        facecolor='white', transparent=False, dpi=150,
                        bbox_inches='tight')
            plt.close()

        else:
            fig, ax = plt.subplots()
            ax.grid(True)
            for i, (label, dff) in enumerate(plot_dataframe.groupby('label')):
                ax.scatter(dff['x'], dff['y'], label=label, marker='o',
                           color=self.colors[i], s=size, linewidth=0.25,
                           edgecolor='black', zorder=10)
            ax.legend()
            ax.set_xlabel('LDA_1')
            ax.set_ylabel('LDA_2')
            plt.savefig(os.path.join(save_folder_path, 'lda_projected.svg'),
                        facecolor='white', transparent=False, dpi=150,
                        bbox_inches='tight')
            plt.close()

    def plot_recognition_lda_results(self, train_dataframe, coordinates, labels, unknown_threshold, save_folder_path):
        size = 25
        has_z = 'z' in train_dataframe.columns

        columns = ['x', 'y'] + (['z'] if has_z else [])
        coord_values = [value for value in coordinates if len(value) > 0]
        coord_labels = [labels[i] for i, value in enumerate(coordinates) if len(value) > 0]
        df_x = pd.DataFrame(coord_values, columns=columns).assign(label=coord_labels)

        color_mapping = {label: self.colors[i] for i, (label, _) in enumerate(train_dataframe.groupby('label'))}

        def plot_2d(x_col, y_col, filename):
            fig, ax = plt.subplots(figsize=(10, 6))
            ax.grid(True)

            for i, (label, dff) in enumerate(train_dataframe.groupby('label')):
                ax.scatter(dff[x_col], dff[y_col], label=f'{label} train', marker='s',
                           color=self.colors[i], s=size, linewidth=0.25,
                           edgecolor='black', zorder=10)

            for label, dff in df_x.groupby('label'):
                if label == 'Air':
                    continue
                elif label == 'Unknown':
                    ax.scatter(dff[x_col], dff[y_col], label=label, marker='x',
                               color='black', s=size, linewidth=1,
                               edgecolor='black', zorder=10)
                else:
                    ax.scatter(dff[x_col], dff[y_col], label=label, marker='o',
                               color=color_mapping.get(label, 'grey'), s=size,
                               linewidth=1, edgecolor='black', zorder=10)

            ax.legend(loc='upper left', bbox_to_anchor=(1.02, 1), borderaxespad=0.)
            plt.tight_layout(rect=(0.0, 0.0, 0.8, 1.0))
            if unknown_threshold is None:
                ax.set_xlabel(f'{x_col}')
            else:
                ax.set_xlabel(f'{x_col} (threshold: {unknown_threshold:.6f})')
            ax.set_ylabel(y_col)
            plt.savefig(os.path.join(save_folder_path, filename), facecolor='white',
                        transparent=False, dpi=150, bbox_inches='tight')
            plt.close()

        if has_z:
            plot_2d('x', 'y', 'lda_projected_xy.svg')
            plot_2d('x', 'z', 'lda_projected_xz.svg')
            plot_2d('y', 'z', 'lda_projected_yz.svg')

            fig = plt.figure(figsize=(10, 7))
            ax = fig.add_subplot(111, projection='3d')

            for i, (label, dff) in enumerate(train_dataframe.groupby('label')):
                ax.scatter(dff['x'], dff['y'], dff['z'], label=f'{label} train', marker='s',
                           color=self.colors[i], s=size, linewidth=0.25,
                           edgecolor='black', depthshade=True)

            for label, dff in df_x.groupby('label'):
                if label == 'Air':
                    continue
                elif label == 'Unknown':
                    ax.scatter(dff['x'], dff['y'], dff['z'], label=label, marker='x',
                               color='black', s=size, linewidth=1, edgecolor='black')
                else:
                    ax.scatter(dff['x'], dff['y'], dff['z'], label=label, marker='o',
                               color=color_mapping.get(label, 'grey'), s=size,
                               linewidth=1, edgecolor='black')

            ax.set_xlabel('x')
            ax.set_ylabel('y')
            ax.set_zlabel('z')
            ax.legend(loc='upper left', bbox_to_anchor=(1.02, 1))
            plt.tight_layout()
            plt.savefig(os.path.join(save_folder_path, 'lda_projected_3d.svg'),
                        facecolor='white', transparent=False, dpi=150, bbox_inches='tight')
            plt.close()

        else:
            plot_2d('x', 'y', 'lda_projected.svg')


    def plot_single_feat_stats(self, data_feat, data_labels, save_folder_path, columns):        
        #df = pd.DataFrame(data_feat)          
        scaler = preprocessing.MinMaxScaler() 
        df_scaled = scaler.fit_transform(data_feat) #np.array(data_feat))#df.values)        
        
        df = pd.DataFrame(df_scaled, columns=columns)#[f'R {i}' for i in range(1, data_feat.shape[1]+1)]) 
        df['gas'] = data_labels
        
        fig, ax = plt.subplots(figsize=(17,8))
        
        for i, dff in df.groupby('gas'):
            dff = dff.filter(regex=("R *"))
            dff_data = dff.values.T
            ax.step(range(0, dff_data.shape[0]), dff_data, linewidth=0.1, color=self.colors[self.gas_numbers[i]])
            ax.step(range(0, dff_data.shape[0]), np.mean(dff_data, axis=1), linewidth=1.5, color=self.colors[self.gas_numbers[i]], label=i)
        
        plt.xticks(ticks=range(0, len(columns)),labels=columns)
        
        ax.legend(loc='upper right')
        ax.grid(True)
        
        plt.savefig(os.path.join(save_folder_path, 'single_feature_stats.png'), facecolor='white', transparent=False, dpi=150)
        

    def save_dot_plot_square(self, plot_data):
        print('Saving dot plots')

        plot_data["time"] = pd.to_datetime(plot_data["timestamps"], format='%d.%m.%Y %H:%M:%S')
        plot_data["time"] = (plot_data['time'] - plot_data['time'].iloc[0]).dt.total_seconds()

        all_names = [l[0] for l in self.gas_labels]

        series = plot_data['sources'].unique()
        for seria in series:
            data = plot_data.loc[plot_data['sources'] == seria].copy()
            data.reset_index(drop=True, inplace=True)
            data['time'] = (data['time'] - data.at[0, "time"])

            a = data.loc[:, ["y_test"]]
            b = data.loc[:, ["time"]]

            pulse_time = []
            start_pulse_time = 0
            for i in b.index:
                if a.iloc[i, 0] > 0: # some gas, not air
                    pulse_time.append(b.iloc[i, 0] - start_pulse_time)
                else: # air
                    start_pulse_time = b.iloc[i, 0]
                    pulse_time.append(0)

            data["gas_time"] = pd.to_numeric(pulse_time)

            y_hat = data['y_hat']
            y_test = data['y_test']
            
            for i in range(0, len(y_test)):
                if y_test[i] == 0:
                    y_hat[i] = None
                    y_test[i] = None
                    
            data['y_hat'] = y_hat
            data['y_test'] = y_test
                    
            plt.figure()
            palette_name = sns.color_palette("husl", len(all_names))
            
            plot = sns.scatterplot(x=data.time, y=data["gas_time"], data=data,
                                   hue = "y_test", marker='s', s = 150, alpha=0.5, hue_order=list(range(len(all_names))),
                                   palette=palette_name)
            handles, _ = plot.get_legend_handles_labels()

            plot.axes.legend(loc="upper left", bbox_to_anchor=(1, 1), handles=handles, labels=all_names, ncol=1)
            
            sns.scatterplot(x=data.time, y=data["gas_time"], data=data,
                            hue="y_hat", marker='s', s=50, linewidth=0, hue_order=list(range(len(all_names))), ax=plot.axes, legend=None,
                            palette=palette_name)
            plot.figure.set_figwidth(len(data) // 350)

            plot.figure.set_figheight((plot.axes.get_ylim()[1] - plot.axes.get_ylim()[0]) // 100)
            plot.figure.set_facecolor('white')

            pic_name = seria.split('/')[-1]

            fig = plot.get_figure()
            
            if 'save_svg' in self.config:
                fig.savefig(os.path.join(self.save_folder_path, f'{pic_name}_dot_plot.svg'))
            else:
                fig.savefig(os.path.join(self.save_folder_path, f'{pic_name}_dot_plot.png'))

    def save_dot_plot(self, plot_data):
        print('Saving dot plots')

        plot_data["time"] = pd.to_datetime(plot_data["timestamps"], format='%d.%m.%Y %H:%M:%S')
        plot_data["time"] = (plot_data['time'] - plot_data['time'].iloc[0]).dt.total_seconds()

        all_names = [l[0] for l in self.gas_labels]

        series = plot_data['sources'].unique()
        for seria in series:
            data = plot_data.loc[plot_data['sources'] == seria].copy()
            data.reset_index(drop=True, inplace=True)
            data['time'] = (data['time'] - data.at[0, "time"])

            a = data.loc[:, ["y_test"]]
            b = data.loc[:, ["time"]]

            pulse_time = []
            start_pulse_time = 0
            for i in b.index:
                if a.iloc[i, 0] > 0: # some gas, not air
                    pulse_time.append(b.iloc[i, 0] - start_pulse_time)
                else: # air
                    start_pulse_time = b.iloc[i, 0]
                    pulse_time.append(0)

            data["gas_time"] = pd.to_numeric(pulse_time)

            plt.figure()
            palette_name = sns.color_palette("husl", len(all_names))
            plot = sns.scatterplot(x=data.time, y=data["gas_time"], data=data,
                                   hue="y_test", s=200, alpha=0.5, hue_order=list(range(len(all_names))),
                                   palette=palette_name)
            handles, _ = plot.get_legend_handles_labels()

            plot.axes.legend(loc="lower left", bbox_to_anchor=(0.95, 0.75), handles=handles, labels=all_names)
            sns.scatterplot(x=data.time, y=data["gas_time"], data=data,
                            hue="y_hat", marker='o', hue_order=list(range(len(all_names))), ax=plot.axes, legend=None,
                            palette=palette_name)
            plot.figure.set_figwidth(len(data) // 350)

            plot.figure.set_figheight((plot.axes.get_ylim()[1] - plot.axes.get_ylim()[0]) // 100)
            plot.figure.set_facecolor('white')

            pic_name = seria.split('/')[-1]

            fig = plot.get_figure()
            
            if 'save_svg' in self.config:
                fig.savefig(os.path.join(self.save_folder_path, f'{pic_name}_dot_plot.svg'))
            else:
                fig.savefig(os.path.join(self.save_folder_path, f'{pic_name}_dot_plot.png'))
                
        
