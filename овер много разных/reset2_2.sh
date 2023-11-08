#!/bin/sh
# сценарий удаления ФС
# Задание 2.1

cd /mnt/new_disk/
rm -rf *
umount -l /mnt/new_disk
rm /tmp/my_sys_2M.img
rmdir /mnt/new_disk
