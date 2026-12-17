# Модуль 5 · Задание 1. Hello World

Модуль ядра Linux `hello` выводит в журнал ядра два сообщения. При загрузке функция `hello_init()` записывает `Hello, world!`, при выгрузке `hello_exit()` записывает `Goodbye, world`. Обе функции используют `printk()` с уровнем `KERN_INFO`.

[Исходный код](./hello.c) · [Makefile](./Makefile)

## Сборка и проверка модуля

Версию запущенного ядра определила командой `uname -r`.

![Версия ядра Linux 7.0.0-44-generic](screenshots/kernel.png)

В каталоге `Module5/task1` собрала модуль и проверила сведения о файле `hello.ko`.

```bash
make
modinfo ./hello.ko
```

| Поле | Значение |
| --- | --- |
| Автор | Alexandra Kostenkova |
| Описание | Hello World kernel module for Eltex course |
| Обозначение лицензии | `LOL` |

![Вывод modinfo с автором, описанием, лицензией и версией ядра](screenshots/modinfo.png)

Версия в поле `vermagic` совпадает с выводом `uname -r` — `7.0.0-44-generic`.

## Загрузка

На ноутбуке включён Secure Boot, поэтому перед загрузкой я подписала `hello.ko` ключом, сертификат которого зарегистрирован в MOK (Machine Owner Key).

```bash
sudo insmod ./hello.ko
lsmod | grep hello
sudo dmesg | tail -n5
```

![Модуль hello в списке lsmod и сообщение Hello, world! в журнале ядра](screenshots/load.png)

Модуль появился в списке `lsmod`, а в журнале — сообщение `Hello, world!`. Предупреждения `taints kernel` связаны со сборкой модуля вне дерева исходников ядра и с тем, что ядро не распознаёт `LOL` как GPL-совместимую лицензию.

## Выгрузка

```bash
sudo rmmod hello
lsmod | grep hello
sudo dmesg | tail -n5
```

![После rmmod поиск в lsmod ничего не вывел, в последней строке журнала видно Goodbye, world](screenshots/unload.png)

После выгрузки команда `lsmod | grep hello` ничего не вывела. Последняя строка журнала содержит `Goodbye, world`. Оба обработчика отработали успешно.
