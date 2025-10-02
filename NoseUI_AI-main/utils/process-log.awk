! /Set Flow/ { next; }
/dry_air/ {  print $1" "$2"\tdry_air"; next }
/methanol/ { print $1" "$2"\tmethanol"; next }
/ethanol/ {  print $1" "$2"\tethanol"; next }
/water/ {    print $1" "$2"\twater"; next }
/ammonia/ {  print $1" "$2"\tammonia"; next }
/acetone/ {  print $1" "$2"\tacetone"; next }
