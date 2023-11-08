#!/bin/sh
# сценарий создания и монтирования ФС
# Задание 2.1

truncate -s 2M /tmp/my_sys_2M.img # файл заданного размера
mkfs.ext2 /tmp/my_sys_2M.img # созд. ФС ext2
mkdir /mnt/new_disk # созд.точку монтирования
mount /tmp/my_sys_2M.img /mnt/new_disk # монтируем ФС
df -H /mnt/new_disk

mkdir /mnt/new_disk/new_dir # создаем каталог в новой ФС

cd /mnt/new_disk/new_dir
i=1; while dd if=/dev/zero of=/mnt/new_disk/new_dir/file_$i bs=1K count=1; do echo file_$i; i=$[i+1];done
