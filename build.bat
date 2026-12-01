@echo off

cd .\build\tools\
python shadercross.py %*
python build.py %*
cd ..\..\
