# Python-модели

В этой директории находится Python-код для обучения двух CNN:

- `shape_cnn_7x7` — распознавание фигур `square`, `triangle`, `circle`
- `digit_cnn_14x14` — распознавание рукописных цифр на изображениях `14x14`, полученных из MNIST

## Подготовка окружения

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
pip install torch torchvision --index-url https://download.pytorch.org/whl/cpu
```

## Обучение

```bash
python train_shapes_cnn.py
python train_digits_cnn.py
```

Артефакты сохраняются в `python_model/artifacts/`.

Для каждой модели создаются файлы:

- `.pt` — checkpoint PyTorch
- `.bin` — бинарные веса `float32`
- `.txt` — веса в текстовом виде

## Повторный экспорт весов

Если обучение уже было выполнено и нужно только заново собрать `.bin` и `.txt` из существующих `.pt`, можно запустить:

```bash
python export_checkpoints.py
```

## Использование в прошивке

Прошивка ESP32 использует те же CNN-архитектуры и читает веса напрямую из `.bin`.

На корень SD-карты нужно положить:

- `shape_cnn_7x7.bin`
- `digit_cnn_14x14.bin`

Со стороны прошивки используются пути:

- `/shape_cnn_7x7.bin`
- `/digit_cnn_14x14.bin`
