BEGIN {
    y_prev = 0
    y_prev_prev = 0
    nsuccess_1 = 0
    nsuccess_2 = 0
    nfail = 0
    checknext = 0
    false_alarms = 0
    false_alarms_2 = 0
    was_false_alarm = 0
    was_false_alarm_2 = 0
    gas_trail = 0
}

{
    if (was_false_alarm && ($3 != 0))
    {
        #print
        false_alarms -= 1
    }

    detected = ($2 != 0)
    if (y_prev == 0 && $3 != 0)
    {
        if (detected)
        {
            nsuccess_1 += 1 
            checknext = 0
        }
        else
            checknext = 1
    }
    if (y_prev_prev == 0 && y_prev != 0 && $3 != 0 && checknext)
    {
        if (detected)
            nsuccess_2 += 1
        else {
#            print
            nfail += 1
        }
        checknext = 0
    }
    if (detected && ($3 != 0))
        gas_trail = 1
    if (gas_trail)
        gas_trail = detected;
    if (detected && ($3 == 0) && !gas_trail)
    {
        if (was_false_alarm && !was_false_alarm_2)
        {
#            print
            false_alarms_2 += 1
            was_false_alarm_2 = 1
        }
            
        if (!was_false_alarm && (y_prev == 0) && (y_prev_prev == 0))
        {
            false_alarms += 1
            was_false_alarm = 1
#            print
        }
    }
    else
    {
        was_false_alarm = 0
        was_false_alarm_2 = 0
    }
    
    y_prev_prev = y_prev
    y_prev = $3
}

END {
    print("Detection by 1-st sample: ", nsuccess_1) 
    print("Detection by 2-nd sample: ", nsuccess_2) 
    print("Failures: ", nfail) 
    print("False alarms: ", false_alarms) 
    print("False alarms 2 samples in a row: ", false_alarms_2) 
}
