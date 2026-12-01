@echo off

cd .\build\tools\
python shaders.py %*
python build.py %*
cd ..\..\
