TCP сервер - OC Windows, poll
TCP клиент - OC Linux, g++ 5.x

+7xxxxxxxxxx +7xxxxxxxxxx hh:mm:ss Message
где
+7xxxxxxxxxx - номер телефона, длина 12, x - цифра 0-9
hh:mm:ss - время, например: 23:14:51
Message - текст неограниченной длины, до конца строки.
Части записи отделяются друг от друга пробелом (одним).

UDP сервер - OC Linux, select
UDP клиент - OC Windows, select()


Для винды
если руби, то в папке stubs через cmd ruby tcpserveremul.rb порт
клиент так же, только там ip:port и файл 
если свой, то в папке где .exe через cmd tcpclient.exe ip:port filename.txt 
Для линукса
./tcpserver port твой серв
эмулятор в stubs ruby tcpclientemul.rb ip:port filename.txt
У меня был udpclient на линуксе, вот прям так я запускал его
./udpclient 127.0.0.1:9000 filename.txt
Для руби сервера из stubs ruby udpserveremul.rb port port