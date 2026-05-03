from __future__ import annotations

import torch
from torch.utils.data import DataLoader, random_split

try:
    from common import SHAPE_NAMES, ShapeCnn7x7, ShapeDataset7x7, prepare, save_artifacts, train
except ModuleNotFoundError:
    from python_model.common import SHAPE_NAMES, ShapeCnn7x7, ShapeDataset7x7, prepare, save_artifacts, train


def main() -> None:
    seed = 42
    device = prepare(seed)

    dataset = ShapeDataset7x7(size=18_000, seed=seed)
    train_size = int(len(dataset) * 0.8)
    valid_size = len(dataset) - train_size
    train_dataset, valid_dataset = random_split(
        dataset,
        [train_size, valid_size],
        generator=torch.Generator().manual_seed(seed),
    )

    train_loader = DataLoader(train_dataset, batch_size=128, shuffle=True)
    valid_loader = DataLoader(valid_dataset, batch_size=256, shuffle=False)

    model = ShapeCnn7x7()
    history = train(
        model=model,
        train_loader=train_loader,
        valid_loader=valid_loader,
        epochs=12,
        learning_rate=1e-3,
        device=device,
    )

    save_artifacts(
        model=model.cpu(),
        model_name="shape_cnn_7x7",
        history=history,
        metadata={
            "classes": SHAPE_NAMES,
            "input_shape": [1, 7, 7],
            "seed": seed,
        },
    )


if __name__ == "__main__":
    main()
