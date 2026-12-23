# Сборка и запуск Lukar Engine на Android (Termux + Termux:X11)

Руководство по настройке среды разработки, компиляции SDL3 с поддержкой X11/Vulkan и запуску движка на смартфоне без использования ПК.

---

## 1. Подготовка приложений

1. Установите **Termux** из F-Droid или с GitHub (версия из Google Play устарела и не поддерживается).
2. Установите приложение **Termux:X11** (`termux-x11-*-default-release.apk`) со страницы релизов [Termux:X11 на GitHub](https://github.com/termux/termux-x11/releases).
3. Откройте Termux и выдайте доступ к памяти телефона (если планируете редактировать код через сторонний редактор вроде Squircle CE):

```bash
termux-setup-storage
```

4. *(Рекомендуется для Android 12+)* В настройках телефона («Для разработчиков») отключите ограничение дочерних процессов (**Disable child process restrictions**), чтобы Android не закрывал Termux во время компиляции с ошибкой `signal 9`.

---

## 2. Настройка репозиториев и установка пакетов

1. Выберите быстрое зеркало репозиториев:

```bash
termux-change-repo
```

*(Выберите **Main repository** и отметьте ближайшее зеркало, например `mirror.mephi.ru`.)*

2. Обновите систему и установите компилятор, X11, Python и зависимости:

```bash
pkg update && pkg upgrade -y
pkg install -y x11-repo
pkg install -y clang cmake ninja git pkg-config python
pkg install -y termux-x11-nightly openbox xorg-xsetroot
pkg install -y libx11 libxext libxrandr libxcursor libxi
pkg install -y libglvnd mesa libandroid-shmem
```

3. Замените программный загрузчик Vulkan на нативный Android-загрузчик (чтобы задействовать видеочип телефона):

```bash
apt remove -y vulkan-loader-generic
apt install -y vulkan-headers vulkan-loader-android vulkan-wrapper-android
apt install -y angle-android virglrenderer-android mesa-zink
```

---

## 3. Сборка SDL3 с поддержкой X11 и Vulkan

В Termux стандартный CMake определяет систему как `Android` и отключает X11. Чтобы собрать SDL3 для вывода в Termux:X11, нужно явно указать целевую систему Linux и сбросить макрос `__ANDROID__`.

1. Склонируйте репозиторий SDL3 и настройте конфигурацию CMake:

```bash
cd ~
git clone https://github.com/libsdl-org/SDL.git --depth 1
cd SDL

rm -rf build && \
CFLAGS="-U__ANDROID__ -I$PREFIX/include" \
CXXFLAGS="-U__ANDROID__ -I$PREFIX/include" \
LDFLAGS="-L$PREFIX/lib -landroid-shmem" \
cmake -S . -B build -G Ninja \
  -DCMAKE_SYSTEM_NAME=Linux \
  -DCMAKE_INSTALL_PREFIX=$PREFIX \
  -DCMAKE_PREFIX_PATH=$PREFIX \
  -DSDL_X11=ON \
  -DSDL_VULKAN=ON \
  -DSDL_OPENGL=ON \
  -DSDL_OPENGLES=ON \
  -DSDL_KMSDRM=OFF \
  -DSDL_WAYLAND=OFF \
  -DSDL_TESTS=OFF
```

> [!NOTE]
> Перед запуском сборки убедитесь, что в выводе конфигурации CMake в строке `Video drivers:` присутствует `x11`.

2. Соберите и установите библиотеку:

```bash
cmake --build build -j$(nproc) && cmake --install build
cd ~
```

---

## 4. Клонирование и сборка Lukar Engine

> [!IMPORTANT]
> Раздел `/storage/shared` на Android смонтирован с флагом `noexec`, поэтому скомпилированный бинарник нельзя запускать из общей памяти телефона. Храните и собирайте рабочую копию внутри домашней папки Termux (`~/Lukar-Engine`).

1. Склонируйте репозиторий и выдайте права на выполнение скриптам:

```bash
cd ~
git clone https://github.com/LukovDev/Lukar-Engine.git
cd Lukar-Engine
chmod +x build.sh run.sh
```

*(Если вы работаете со своим форком, замените `LukovDev` на ваш никнейм на GitHub.)*

2. **Временный фикс для Android (Bionic):** в стандартной библиотеке `<stdlib.h>` на Android уже объявлена системная функция `random()`, из-за чего возникает конфликт имён с `src/core/random.h`. Переименуйте её локально (с учётом границ слов):

```bash
find src -type f \( -name "*.c" -o -name "*.h" \) -exec sed -i 's/\<random\>/lukar_random/g' {} +
```

3. Запустите сборку с указанием путей Termux:

```bash
export C_INCLUDE_PATH=$PREFIX/include
export LIBRARY_PATH=$PREFIX/lib
export LD_LIBRARY_PATH=$PREFIX/lib
./build.sh
```

---

## 5. Запуск окна в Termux:X11

Создайте удобный скрипт запуска `~/start_x11.sh`, чтобы не вводить переменные окружения каждый раз:

```bash
cat << 'EOF' > ~/start_x11.sh
#!/bin/bash
termux-x11 :0 &
sleep 2
export DISPLAY=:0
export C_INCLUDE_PATH=$PREFIX/include
export LIBRARY_PATH=$PREFIX/lib
export LD_LIBRARY_PATH=$PREFIX/lib
export SDL_VIDEO_DRIVER=x11
openbox &
cd ~/Lukar-Engine
LD_PRELOAD=$PREFIX/lib/libSDL3.so ./run.sh
EOF
chmod +x ~/start_x11.sh
```

Запустите `~/start_x11.sh` и переключитесь в приложение **Termux:X11** — откроется окно `Lukar Engine | Editor`. Для остановки программы вернитесь в Termux и нажмите `Ctrl + C`.

---

## 6. Ежедневная шпаргалка команд

* **Собрать и запустить движок:** `~/start_x11.sh` *(после запуска переключитесь в приложение Termux:X11)*.
* **Остановить движок:** нажмите `Ctrl + C` в окне Termux *(или принудительно закройте всё: `pkill -f "Lukar|termux-x11|openbox"`)*.
* **Перейти в рабочую папку:** `cd ~/Lukar-Engine`
* **Забрать обновления из основного репозитория:** `git pull upstream master`
* **Отправить свои изменения в fork:**
  * Создать ветку: `git checkout -b fix/описание-правки`
  * Добавить файлы: `git add <нужные_файлы>`
  * Сохранить коммит: `git commit -m "Описание правки"`
  * Отправить на GitHub: `git push -u origin fix/описание-правки`
