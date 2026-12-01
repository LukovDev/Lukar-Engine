#!/bin/bash

# Переход в директорию с инструментами:
cd build/tools/

# Запуск скрипта сборки:
python3 shadercross.py "$@"
python3 build.py "$@"
