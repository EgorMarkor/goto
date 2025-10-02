SOURCE=$( dirname "${BASH_SOURCE[0]}" )

if [ $# -ne 1 ]; then
    echo "Usage: $0 path/to/classification_results.csv"
    exit
fi

gawk -F ',' -f $SOURCE/count.awk $1
