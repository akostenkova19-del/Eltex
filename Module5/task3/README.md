# Модуль 5. Задание 3

## Задание

Реализовать мигание индикаторов клавиатуры с помощью `ioctl()`. Управление миганием организовать через `sysfs`.

## Реализация

Модуль `kbleds` создаёт файл `/sys/kernel/kbleds/mask`. При записи функция `mask_store()` проверяет маску и передаёт её драйверу терминала командой `KDSETLED`. Функция `blink()` каждые 500 мс переключает индикаторы. При чтении `mask_show()` возвращает выбранную маску независимо от фазы мигания.

| Маска | Индикаторы |
| --- | --- |
| 0 | Все погашены |
| 1 | Scroll Lock |
| 2 | Num Lock |
| 4 | Caps Lock |
| 7 | Все три |

Для одновременного включения нескольких индикаторов их биты объединяются. Например, маска 5 соответствует Scroll Lock и Caps Lock.

## Сборка модуля

```bash
make
uname -r
modinfo ./kbleds.ko
```


![Версия ядра и сведения о модуле](screenshots/modinfo.png)

## Загрузка модуля

```bash
sudo insmod ./kbleds.ko
lsmod | grep '^kbleds '
ls -l /sys/kernel/kbleds/mask
sudo dmesg | grep 'kbleds: loaded' | tail -n 1
```

После загрузки в каталоге `/sys/kernel/kbleds` появился файл `mask` с правами `0644`. При включённом Secure Boot для загрузки собственного модуля может потребоваться подпись ключом, зарегистрированным в MOK.

![Загрузка модуля kbleds](screenshots/load.png)

## Проверка чтения и записи маски

```bash
p=/sys/kernel/kbleds/mask
cat "$p"
echo 4 | sudo tee "$p"
cat "$p"
echo 7 | sudo tee "$p"
cat "$p"
```

Изначально маска равна 0. После записи `4` выбран Caps Lock, после записи `7` - все три индикатора. 

![Проверка чтения и записи маски](screenshots/blink.png)

## Проверка некорректного ввода и остановки мигания

```bash
echo 8 | sudo tee "$p"
echo abc | sudo tee "$p"
cat "$p"
echo 0 | sudo tee "$p"
cat "$p"
```

Модуль отклоняет значения `8` и `abc`. Предыдущее значение 7 сохраняется. После записи 0 мигание прекращается.

![Проверка некорректного ввода и остановки мигания](screenshots/invalid.png)

## Выгрузка модуля

```bash
sudo rmmod kbleds
lsmod | grep '^kbleds '
ls -l /sys/kernel/kbleds/mask
sudo dmesg | grep 'kbleds:' | tail -n 1
```

После выгрузки файла `mask` нет. Модуль останавливает отложенную работу и возвращает штатное управление индикаторами командой `KDSETLED` со значением `0xff`. В списке `lsmod` модуль отсутствует. В журнале ядра появилось сообщение `kbleds: unloaded`.

![Выгрузка модуля kbleds](screenshots/unload.png)
