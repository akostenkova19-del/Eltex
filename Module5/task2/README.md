# Модуль 5. Задание 2

## Задание

Написать модуль ядра Linux, обеспечивающий обмен данными с пользовательским пространством через файловую систему procfs. Адаптировать структуру обработчиков к версии ядра, исключить магические числа и изолировать переменные модуля с помощью `static`.

## Реализация

Модуль `proc_module` создаёт виртуальный файл `/proc/eltex`. Для записи используется `copy_from_user()`, для чтения — `copy_to_user()`. Обработчики зарегистрированы в структуре `proc_ops`. Позиция чтения определяется через `offp`. Размер буфера — 256 байт, права доступа — `0644`. Для защиты общих данных при чтении и записи используется мьютекс.

## Сборка модуля

```bash
make
modinfo ./proc_module.ko
```

Версия ядра: `7.0.0-44-generic`.

![Информация о модуле](screenshots/modinfo.png)

## Загрузка модуля

```bash
sudo insmod ./proc_module.ko
lsmod | grep proc_module
ls -l /proc/eltex
sudo dmesg | tail -n5
```

После загрузки создаётся файл `/proc/eltex`, в журнале ядра появляется сообщение `Created /proc/eltex`. При включённом Secure Boot модуль необходимо подписать зарегистрированным ключом MOK.

![Загрузка модуля](screenshots/load.png)

## Проверка чтения и записи

```bash
cat /proc/eltex
echo "lol kek" | sudo tee /proc/eltex
cat /proc/eltex
echo "second message" | sudo tee /proc/eltex
cat /proc/eltex
```

Изначально файл пуст. После записи выводится записанная строка. При повторной записи предыдущее сообщение заменяется новым.

![Чтение и запись](screenshots/read_write.png)

## Проверка чтения по частям и ограничения размера буфера

```bash
echo "alexandra" | sudo tee /proc/eltex
dd if=/proc/eltex bs=3 status=none
printf '%0300d' 0 | sudo tee /proc/eltex > /dev/null
```

При чтении блоками по 3 байта сообщение выводится полностью. При попытке записать 300 байт возвращается ошибка `No space left on device` (`ENOSPC`).

![Проверка чтения по частям и переполнения](screenshots/partial_read.png)

```bash
cat /proc/eltex
```

После неудачной записи содержимое буфера не изменилось.

![Проверка сохранности данных](screenshots/buffer_check.png)

## Выгрузка модуля

```bash
sudo rmmod proc_module
lsmod | grep proc_module
ls -l /proc/eltex
sudo dmesg | tail -n5
```

После выгрузки модуль отсутствует в списке загруженных модулей, файл `/proc/eltex` удалён, в журнале ядра появляется сообщение `Removed /proc/eltex`.

![Выгрузка модуля](screenshots/unload.png)
