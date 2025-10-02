set term wxt size 1800,1000
set xdata time
set format x "%d.%m %H:%M:%S"
set key outside
set timefmt "%d.%m %H:%M:%S";
set mouse mouseformat 3

set style fill solid .35 border

path_srs = "'".system("ls ../EN-MS.Chips_Sensing.Studies/1.33.*/*Ace*/raw_data/*Chip*R*.srs")."'"

set datafile separator "\t"

channels = "2 3 6 7 8 9 10 12 13 17 18 19 20 26 27 29 30 31 32 33 34 35 36 37 38"

#channels = "36 37 38"

plot for [i in channels]\
     "< cat ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 6 t "R".i axis x1y1,\
     for [i in channels]\
         "< awk '($4==\"humid_air_400_sccm_40C\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "blue" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($4==\"ammonia_4000_ppm\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "#d1cb15" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($4==\"ethanol_4000_ppm\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "magenta" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($4==\"methanol_4000_ppm\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "cyan" t "" axis x1y1,\
     for [i in channels]\
         "< awk '($4==\"acetone_4000_ppm\") {print}' ".path_srs using (timecolumn(2,"%d.%m.%Y %H:%M:%S")):(column(5+i)) with points pt 1 lc rgb "green" t "" axis x1y1,\
     
pause -1




