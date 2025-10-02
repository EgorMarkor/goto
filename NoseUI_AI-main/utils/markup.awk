function gasshift(gas_id)
{
    if (gas_id == "acetone")  return 11
    if (gas_id == "methanol") return 10
    if (gas_id == "ethanol")  return 17
    if (gas_id == "water")    return 9
    if (gas_id == "ammonia")  return 23
    return 3; # dry_air
 }

function nshifted(gas_id, d)
{
    u = gasshift(gas_id)
    
    for (i = 0; i <= 38; i++)
	if (u + i * 28.0 / 38.0 > d)
	    return 38 - i
    return 0
}


function nshifted2(gas_id, d)
{
    u = gasshift(gas_id)
    
    for (i = 0; i <= 38; i++)
	if (u + i * 28.0 / 38.0 > d + 28)
	    return 38 - i
    return 0
}

BEGIN {
  NSHIFTED = 0;
  NSHIFTED2 = 0;
  getline < "log-flow.txt"
  gas_id = $2
  ts = gensub(/ ([0-9]):/," 0\\1:","g",$1)
  gas_time = mktime(sprintf("%04d %02d %02d %02d %02d %02d", substr(ts,7,4), substr(ts,4,2), substr(ts,1,2), substr(ts,12,2), substr(ts,15,2), substr(ts,18,2)))
  getline < "log-flow.txt"
  next_gas_id = $2
  ts = gensub(/ ([0-9]):/," 0\\1:","g",$1)
  gas_until = mktime(sprintf("%04d %02d %02d %02d %02d %02d", substr(ts,7,4), substr(ts,4,2), substr(ts,1,2), substr(ts,12,2), substr(ts,15,2), substr(ts,18,2)))
  FIRSTLINE = 1
  DATA = 0
  for(i = 1; i <= 43; i++ )
  {
    prev_prev_values[i] = 0;
    prev_values[i] = 0;
    cur_values[i] = 0;
  }
}

# table header line
/Sys time/ { printf("%s\t%s\n", $0, "Gas_name_fixed"); DATA=1; next }

# rest of header
!DATA { print; next }

FIRSTLINE {
  for(i = 1; i <= 43; i++ )
    prev_prev_values[i] = $(i);
  
  prev_gas_id = gas_id
  prev_prev_gas_id = gas_id
  
  FIRSTLINE = 0;
  getline
  for (i = 1; i <= 43; i++ )
  {
    prev_values[i] = $(i);
  }
  next
}

{
  ts = gensub(/ ([0-9]):/," 0\\1:","g",$2)
  cur_time = mktime(sprintf("%04d %02d %02d %02d %02d %02d", substr(ts,7,4), substr(ts,4,2), substr(ts,1,2), substr(ts,12,2), substr(ts,15,2), substr(ts,18,2)))

  for (i = 1; i <= 43; i++ )
    cur_values[i] = $(i);
  
  if (cur_time > gas_until)
  {
#      printf("sh1 = %d, sh2 = %d\n",
#	     nshifted(next_gas_id, cur_time - gas_until),
#	     nshifted2(next_gas_id, cur_time - gas_until))
    NSHIFTED = nshifted(next_gas_id, cur_time - gas_until)
    NSHIFTED2 = nshifted2(next_gas_id, cur_time - gas_until)
	     
    #printf("! %s | %d\n", ts, cur_time - gas_until)
    gas_id = next_gas_id
    gas_time = gas_until
    if ((getline < "log-flow.txt") != 0)
    {
      next_gas_id = $2
      ts = gensub(/ ([0-9]):/," 0\\1:","g",$1)
      gas_until = mktime(sprintf("%04d %02d %02d %02d %02d %02d", substr(ts,7,4), substr(ts,4,2), substr(ts,1,2), substr(ts,12,2), substr(ts,15,2), substr(ts,18,2)))
    }
    else
    {
      exit
    }
  }
  for (i = 1; i <= 5; i++ )
  {
    printf("%s\t", prev_prev_values[i]);
  }
  for (i = 1; i <= NSHIFTED2; i++ )
    printf("%s\t", cur_values[5 + i]);
  for (i = NSHIFTED2 + 1; i <= NSHIFTED; i++ )
    printf("%s\t", prev_values[5 + i]);
  for (i = NSHIFTED + 1; i <= 38; i++ )
    printf("%s\t", prev_prev_values[5 + i]);
  
  for (i = 1; i <= 38 + 5; i++ )
  {
    prev_prev_values[i] = prev_values[i];
    prev_values[i] = cur_values[i];
  }
  
  printf("%s\n", prev_prev_gas_id)
  prev_prev_gas_id = prev_gas_id
  prev_gas_id = gas_id
}
