cd /tmp/ha; python3 srv.py 8123 > srv.log 2>&1 & A=$!
cd /tmp/ha; java -cp out de.elektroautonews.balkonstrom.B 8124 > b.log 2>&1 & B=$!
sleep 2; python3 /tmp/ha/t2.py $1 2>&1 | sed '/agent-proxy/,$d'; kill $A $B
