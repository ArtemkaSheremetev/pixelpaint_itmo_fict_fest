from __future__ import annotations

import torch
from torch.utils.data import DataLoader, random_split
from torchvision import datasets, transforms

try:
    from common import DigitCnn14x14, prepare, save_artifacts, train
except ModuleNotFoundError:
    from python_model.common import DigitCnn14x14, prepare, save_artifacts, train


def main() -> None:
    seed = 42
    device = prepare(seed)

    transform = transforms.Compose(
        [
            transforms.Resize((14, 14)),
            transforms.ToTensor(),
        ]
    )

    dataset = datasets.MNIST(
        root="python_model/data",
        train=True,
        download=True,
        transform=transform,
    )

    train_size = 54_000
    valid_size = len(dataset) - train_size
    train_dataset, valid_dataset = random_split(
        dataset,
        [train_size, valid_size],
        generator=torch.Generator().manual_seed(seed),
    )

    train_loader = DataLoader(train_dataset, batch_size=128, shuffle=True)
    valid_loader = DataLoader(valid_dataset, batch_size=256, shuffle=False)

    model = DigitCnn14x14()
    history = train(
        model=model,
        train_loader=train_loader,
        valid_loader=valid_loader,
        epochs=6,
        learning_rate=1e-3,
        device=device,
    )

    save_artifacts(
        model=model.cpu(),
        model_name="digit_cnn_14x14",
        history=history,
        metadata={
            "classes": list(range(10)),
            "input_shape": [1, 14, 14],
            "dataset": "MNIST resized to 14x14",
            "seed": seed,
        },
    )


if __name__ == "__main__":
    main()
