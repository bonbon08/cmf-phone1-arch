#!/usr/bin/env bash
# LK/ATF events of the last bootloader runs (expdb partition), to see how a test boot ended.
#   mainline/test/boot73/lk-events.sh [runs]
SSH=$(realpath "$(dirname "$0")/../../../scripts/phone-ssh.sh")
timeout 120 "$SSH" "echo alarm | sudo -S -p '' sh -c 'strings -n 6 /dev/disk/by-partlabel/expdb > /tmp/expdb.txt'
last=\$(grep NT_bootloader_count /tmp/expdb.txt | sed 's/.*count:\([0-9]*\).*/\1/' | sort -n | tail -1)
for c in \$(seq \$((last - ${1:-4} + 1)) \$last); do
    echo \"== run \$c\"
    awk -v c=\"count:\$c \" '/NT_bootloader_count:[0-9]+ ==start==/{f=index(\$0,c)>0} f && /ASSERT|HALT:|decompress kernel|rst from|NONRST_REG2|NOTICE.*(RGU|SYSTIMER\]\[SYST0\] INTS)|Switch to \[|Software version/' /tmp/expdb.txt | uniq | head -12
done"
