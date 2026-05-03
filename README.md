# ESP32 Touch CNN Demo

Проект для ESP32 с сенсорным TFT-дисплеем, который позволяет рисовать фигуры и цифры на сетке, а затем распознавать их локально на устройстве с помощью двух сверточных нейросетей.

## Что умеет проект

- рисование фигур на сетке `7x7`
- распознавание `square`, `triangle`, `circle`
- рисование цифр на сетке `14x14`
- распознавание цифр `0..9`
- инференс прямо на ESP32
- обучение моделей отдельно в `python_model`

## Плата

![ESP32 board](doc/board.png)

Для проекта использовалась плата для разработки CYD
(Cheap Yellow Display) на основе микроконтроллера ESP32-WROOM32

## Примеры работы

### Фигуры

Круг:

![examples](doc/example1.png)

Треугольник:

![examples](doc/example2.png)

### Цифры

Примеры распознавания цифр:

![Digit examples](doc/example3.png)

## Используемые библиотеки

В прошивке используются:

- `Arduino framework`
- `TFT_eSPI` — работа с дисплеем и спрайтами
- `XPT2046_Touchscreen` — работа с контроллером сенсорного экрана
- `SPI` — обмен по SPI
- `SD` и `FS` — чтение весов нейросетей с MicroSD
- `FreeRTOS` — задачи, очереди, семафоры и синхронизация

В Python-части используются:

- `torch`
- `torchvision`
- `numpy`

## Основные модули проекта

- [src/main.cpp](/home/artem/study/lab1/src/main.cpp) — запуск системы, создание задач FreeRTOS, маршрутизация инференса
- [src/ui.cpp](/home/artem/study/lab1/src/ui.cpp) — кнопки, экраны, пользовательский интерфейс
- [src/mode.cpp](/home/artem/study/lab1/src/mode.cpp) — рисование по сетке и хранение изображения
- [src/bsp.cpp](/home/artem/study/lab1/src/bsp.cpp) — низкоуровневая работа с SPI, SD и тачскрином
- [src/neural_network_base.cpp](/home/artem/study/lab1/src/neural_network_base.cpp) — общий runtime для CNN на ESP32
- [src/shape_network_7x7.cpp](/home/artem/study/lab1/src/shape_network_7x7.cpp) — CNN для фигур
- [src/digit_network_14x14.cpp](/home/artem/study/lab1/src/digit_network_14x14.cpp) — CNN для цифр
- [python_model](/home/artem/study/lab1/python_model) — обучение и экспорт моделей

## Как работает система

1. Пользователь рисует изображение на экране.
2. Прошивка сохраняет рисунок в буфер `7x7` или `14x14`.
3. `neuralTaskManager` запускает нужную задачу инференса:
   - `shapeNetwork7x7Task`
   - `digitNetwork14x14Task`
4. Задача создаёт объект сети, загружает веса из `.bin` файла на SD-карте и выполняет `forward()`.
5. Результат выводится обратно на экран.

Основные точки входа в прошивке:

- [src/main.cpp](/home/artem/study/lab1/src/main.cpp)
- [src/ui.cpp](/home/artem/study/lab1/src/ui.cpp)
- [src/neural_network_base.cpp](/home/artem/study/lab1/src/neural_network_base.cpp)

## Особенности SPI и аппаратной части

В проекте SPI используется сразу для трёх задач:

- TFT-дисплей
- тачскрин XPT2046
- MicroSD

То есть одна и та же SPI-подсистема участвует:

- в передаче графических данных на дисплей
- в чтении координат и давления с тачскрина
- в чтении файлов весов нейросетей с SD-карты

Из-за этого нельзя просто обращаться ко всем устройствам одновременно. В проекте используется синхронизация через mutex и динамическое переключение SPI-сеансов.

Особенность реализации в том, что дисплей и тач/SD разведены по разным SPI-настройкам:

- `TFT_eSPI` собран с `USE_HSPI_PORT`
- тачскрин и MicroSD работают через отдельный `SPIClass mySpi = SPIClass(VSPI)`

Это позволяет не смешивать обмен с дисплеем и обмен с тачскрином/SD в одном куске кода.

При этом тачскрин и SD уже делят один и тот же `VSPI`, поэтому в [src/bsp.cpp](/home/artem/study/lab1/src/bsp.cpp) используется:

- регистрация устройств через `bsp::registerSpiDevices(...)`
- общий mutex `vspiM`
- явное динамическое переключение SPI-сеанса между `SD` и `XPT2046`

Алгоритм работы с SD такой:

1. взять `vspiM`
2. остановить текущую SPI-сессию
3. выполнить `SD.begin(...)`
4. прочитать данные
5. завершить `SD.end()`
6. заново поднять SPI для тачскрина
7. отпустить `vspiM`

Это сделано для того, чтобы тачскрин и SD не конфликтовали на общей SPI-шине.

Таким образом:

- дисплей использует SPI для вывода изображения
- тачскрин использует SPI для чтения касаний
- SD-карта использует SPI для загрузки весов
- доступ к общей SPI-части синхронизируется через mutex
- при переходе между устройствами SPI-сеанс перенастраивается динамически

## Калибровка тачскрина

Коэффициенты калибровки хранятся в [src/app_context.cpp](/home/artem/study/lab1/src/app_context.cpp) в массиве `calibData[6]`.

Преобразование сырых координат тачскрина в координаты дисплея выполняется как аффинное преобразование:

- `x_screen = (a*x_raw + b*y_raw + c) / 100000`
- `y_screen = (d*x_raw + e*y_raw + f) / 100000`

Такой вид коэффициентов обычно получают по нескольким калибровочным точкам методом наименьших квадратов. Это позволяет не просто линейно масштабировать координаты, а компенсировать перекос, сдвиг и неточную установку сенсорного слоя.

## Фильтрация тачскрина

В проекте используется простая, но практичная фильтрация касаний:

- считывание выполняется в `touchTask`
- опрос идёт с периодом примерно `15 ms`
- слабые касания отбрасываются по порогу `z > 50`
- для давления используется медианный фильтр по 5 последним значениям `z`
- после медианы применяется дополнительная коррекция `p2.z = (mz >> 1) - 5`

Это даёт два полезных эффекта:

- убирает одиночные выбросы по давлению
- снижает ложные срабатывания и дрожание касания

Дополнительно в [src/main.cpp](/home/artem/study/lab1/src/main.cpp) для кнопок используется временной барьер `200 ms`, чтобы уменьшить повторные нажатия от одного касания.

## Архитектура сетей

### 1. Shape CNN 7x7

Назначение: распознавание трёх фигур на изображении `1x7x7`.

Архитектура:

1. `Conv2d(1 -> 8, kernel=3, padding=1)`
2. `ReLU`
3. `Conv2d(8 -> 16, kernel=3, padding=1)`
4. `ReLU`
5. `Flatten`
6. `Linear(16*7*7 -> 32)`
7. `ReLU`
8. `Linear(32 -> 3)`

Классы:

- `0 = square`
- `1 = triangle`
- `2 = circle`

Реализация:

- Python: [python_model/common.py](/home/artem/study/lab1/python_model/common.py)
- ESP32: [src/shape_network_7x7.cpp](/home/artem/study/lab1/src/shape_network_7x7.cpp)

### 2. Digit CNN 14x14

Назначение: распознавание рукописных цифр на изображении `1x14x14`.

Архитектура:

1. `Conv2d(1 -> 8, kernel=3, padding=1)`
2. `ReLU`
3. `MaxPool2d(2x2)`
4. `Conv2d(8 -> 16, kernel=3, padding=1)`
5. `ReLU`
6. `Flatten`
7. `Linear(16*7*7 -> 64)`
8. `ReLU`
9. `Dropout(0.1)` в Python-обучении
10. `Linear(64 -> 10)`

Классы:

- `0..9`

Реализация:

- Python: [python_model/common.py](/home/artem/study/lab1/python_model/common.py)
- ESP32: [src/digit_network_14x14.cpp](/home/artem/study/lab1/src/digit_network_14x14.cpp)

Примечание:

- На ESP32 используется только инференс.
- `Dropout` работает только при обучении в Python и не участвует в вычислениях на устройстве.

## Python-модели

Python-часть лежит в [python_model](/home/artem/study/lab1/python_model).

Подготовка окружения:

```bash
cd /home/artem/study/lab1
python3 -m venv python_model/.venv
source python_model/.venv/bin/activate
pip install -r python_model/requirements.txt
pip install torch torchvision --index-url https://download.pytorch.org/whl/cpu
```

Обучение:

```bash
python python_model/train_shapes_cnn.py
python python_model/train_digits_cnn.py
```

Повторный экспорт весов без нового обучения:

```bash
python python_model/export_checkpoints.py
```

## Какие файлы генерируются

После обучения артефакты сохраняются в [python_model/artifacts](/home/artem/study/lab1/python_model/artifacts):

- `.pt` — PyTorch checkpoint
- `.bin` — бинарные веса `float32`
- `.txt` — те же веса в текстовом виде

Для прошивки нужны именно:

- `shape_cnn_7x7.bin`
- `digit_cnn_14x14.bin`

## Какие файлы ждёт прошивка на SD

Прошивка открывает веса по путям:

- `/shape_cnn_7x7.bin`
- `/digit_cnn_14x14.bin`

Это видно в [src/main.cpp](/home/artem/study/lab1/src/main.cpp).

## Сборка прошивки

Проект собирается через PlatformIO:

```bash
platformio run
```

Загрузка зависит от вашей платы и способа подключения.

## Структура проекта

- [src](/home/artem/study/lab1/src) — прошивка ESP32
- [include](/home/artem/study/lab1/include) — заголовки
- [python_model](/home/artem/study/lab1/python_model) — обучение, экспорт и артефакты сетей
- [doc](/home/artem/study/lab1/doc) — изображения и примеры работы

## Альтернативные использования устройства:

![Prikol1](doc/prikol1.png)
![Prikol2](doc/prikol2.png)

