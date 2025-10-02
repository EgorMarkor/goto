set term wxt size 1400,560
set xdata time
set format x "%d.%m %H:%M:%S"
set key outside
set timefmt "%d.%m %H:%M:%S";
set mouse mouseformat 3

set style fill solid .35 border

#path_srs = "'".system("ls ../data/10x10x5_open_times_adjusted/*_Experiment_11_2/*R*.srs")."'"
path_srs = "'".system("ls ../data/10x10x5_no_shift/*_Experiment_11_2/*R*.srs")."'"
path_log = "'".system("ls ../data/5.1_oct_2023/*_Experiment_11_2/Log*.txt")."'"

set datafile separator "\t"

#channels = "2 3 6 7 8 9 10 12 13 17 18 19 20 26 27 29 30 31 32 33 34 35 36 37 38"
channels = "2 3"

plot for [i in channels]\
     "< cat ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 6 t "R".i axis x1y1,\
     "< grep dry_air_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "#bbbbbb" nohead t "Air" axis x1y2,\
     "< grep _water_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "blue" nohead t "Water" axis x1y2,\
     "< grep _ammonia_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "#d1cb15" nohead t "Ammonia" axis x1y2,\
     "< grep _ethanol_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "magenta" nohead t "Ethanol" axis x1y2,\
     "< grep _methanol_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "cyan" nohead t "Methanol" axis x1y2,\
     "< grep _acetone_4 ".path_log using (timecolumn(1,"%d.%m.%Y %H:%M:%S")):(0):(0):(1) with vectors lc rgb "green" nohead t "Acetone" axis x1y2

#     for [i in channels]\
         "< awk '($45==\"water\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "blue" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($45==\"ammonia\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "#d1cb15" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($45==\"ethanol\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "magenta" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($45==\"methanol\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "cyan" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($45==\"acetone\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "green" t "" axis x1y1,\

pause -1


