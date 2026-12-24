# Модуль 5. Задание 4

## Задание

Написать модуль ядра Linux для обмена данными с пользовательским пространством через символьное устройство.

## Реализация

Модуль `chardev` создаёт символьное устройство `/dev/chardev`. Обработчики открытия, чтения, записи и закрытия зарегистрированы в структуре `file_operations`. Для записи используется `copy_from_user()`, для чтения - `simple_read_from_buffer()`. Размер буфера - 80 байт.

## Сборка модуля

```bash
make
uname -r
modinfo ./chardev.ko
```

![Сборка модуля](screenshots/modinfo.png)

## Загрузка модуля

```bash
sudo insmod ./chardev.ko
lsmod | grep '^chardev '
ls -l /dev/chardev
grep -w chardev /proc/devices
sudo dmesg | grep 'chardev: created' | tail -n 1
```

После загрузки появился файл `/dev/chardev`. Старший номер устройства совпадает с номером в `/proc/devices`, младший номер равен 0.

![Загрузка модуля](screenshots/load.png)

## Проверка чтения и записи

```bash
sudo cat /dev/chardev
echo "lol kek" | sudo tee /dev/chardev
sudo cat /dev/chardev
echo "second message" | sudo tee /dev/chardev
sudo cat /dev/chardev
```

Изначально буфер пуст. После первой записи команда `cat` вывела `lol kek`, после второй - `second message`. Новое сообщение заменило предыдущее.

![Проверка чтения и записи](screenshots/read_write.png)

## Выгрузка модуля

```bash
sudo rmmod chardev
lsmod | grep '^chardev '
ls -l /dev/chardev
sudo dmesg | grep 'chardev:' | tail -n 1
```

После выгрузки модуль отсутствует в списке `lsmod`, файл `/dev/chardev` удалён.

![Выгрузка модуля](screenshots/unload.png)
