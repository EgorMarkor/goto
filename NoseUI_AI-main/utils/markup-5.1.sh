SOURCE=$( dirname "${BASH_SOURCE[0]}" )

cd $SOURCE/../data/5.1_oct_2023 &&
for F in *; do
    echo $F &&
    mkdir -p ../../data/10x10x5_open_times_adjusted/$F &&
    mkdir -p ../../data/10x10x5_no_shift/$F &&
    cd $F &&
    cat Log* | gawk -f ../../../utils/process-log.awk  > log-flow.txt &&
    for FF in *R*srs; do
	    cat $FF | dos2unix | gawk -F '\t' -v FS='\t' -v OFS='\t' -f ../../../utils/markup.awk > ../../../data/10x10x5_open_times_adjusted/$F/$FF &&
	    cat $FF | dos2unix | gawk -F '\t' -v FS='\t' -v OFS='\t' -f ../../../utils/markup-noshift.awk > ../../../data/10x10x5_no_shift/$F/$FF;
    done &&
    cd ..;
done

