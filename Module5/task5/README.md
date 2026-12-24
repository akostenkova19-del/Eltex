# Модуль 5. Задание 5

## Задание

Написать модуль ядра Linux для обмена сообщениями с пользовательским пространством через Netlink.

## Реализация

Модуль `netlink` создаёт сокет с помощью `netlink_kernel_create()`. Номер протокола - 31. Программа `user` отправляет сообщение через `sendmsg()` и получает ответ через `recvmsg()`. Модуль возвращает полученные данные отправителю с помощью `nlmsg_unicast()`.

## Сборка модуля и программы

```bash
make
uname -r
modinfo ./netlink.ko
```

![Сборка модуля и программы](screenshots/modinfo.png)

## Загрузка модуля

```bash
sudo insmod ./netlink.ko
lsmod | grep '^netlink '
sudo dmesg | grep 'netlink: loaded' | tail -n 1
```

Модуль появился в списке `lsmod`. В журнале ядра указано `netlink: loaded, protocol 31`.

![Загрузка модуля](screenshots/load.png)

## Проверка обмена сообщениями

```bash
./user
./user "Hello, Eltex!"
```

Без аргументов программа отправила `Hello`. При повторном запуске передала строку `Hello, Eltex!`. В обоих случаях ответ ядра совпал с отправленным сообщением.

![Проверка обмена сообщениями](screenshots/exchange.png)

## Выгрузка модуля

```bash
sudo rmmod netlink
lsmod | grep '^netlink '
sudo dmesg | grep 'netlink:' | tail -n 1
```

После выгрузки модуль отсутствует в списке `lsmod`. В журнале ядра появилось сообщение `netlink: unloaded`.

![Выгрузка модуля](screenshots/unload.png)
