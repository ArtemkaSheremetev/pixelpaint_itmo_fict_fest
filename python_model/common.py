from __future__ import annotations

import math
import random
from pathlib import Path

import numpy as np
import torch
from torch import nn
from torch.utils.data import DataLoader, Dataset


ARTIFACTS_DIR = Path(__file__).resolve().parent / "artifacts"
SHAPE_NAMES = ["square", "triangle", "circle"]


class ShapeCnn7x7(nn.Module):
    def __init__(self) -> None:
        super().__init__()
        self.net = nn.Sequential(
            nn.Conv2d(1, 8, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.Conv2d(8, 16, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.Flatten(),
            nn.Linear(16 * 7 * 7, 32),
            nn.ReLU(),
            nn.Linear(32, 3),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return self.net(x)


class DigitCnn14x14(nn.Module):
    def __init__(self) -> None:
        super().__init__()
        self.net = nn.Sequential(
            nn.Conv2d(1, 8, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.MaxPool2d(2),
            nn.Conv2d(8, 16, kernel_size=3, padding=1),
            nn.ReLU(),
            nn.Flatten(),
            nn.Linear(16 * 7 * 7, 64),
            nn.ReLU(),
            nn.Dropout(p=0.1),
            nn.Linear(64, 10),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return self.net(x)


class ShapeDataset7x7(Dataset[tuple[torch.Tensor, int]]):
    def __init__(self, size: int, seed: int = 42) -> None:
        self.size = size
        self.seed = seed

    def __len__(self) -> int:
        return self.size

    def __getitem__(self, index: int) -> tuple[torch.Tensor, int]:
        rng = random.Random(self.seed + index)
        label = index % len(SHAPE_NAMES)
        image = np.zeros((7, 7), dtype=np.float32)

        if label == 0:
            self._draw_square(image, rng)
        elif label == 1:
            self._draw_triangle(image, rng)
        else:
            self._draw_circle(image, rng)

        self._apply_noise(image, rng, index)
        return torch.from_numpy(image).unsqueeze(0), label

    def _draw_square(self, image: np.ndarray, rng: random.Random) -> None:
        side = rng.choice((3, 4, 5))
        top = rng.randint(0, 7 - side)
        left = rng.randint(0, 7 - side)
        image[top : top + side, left : left + side] = 1.0

    def _draw_triangle(self, image: np.ndarray, rng: random.Random) -> None:
        height = rng.choice((3, 4, 5))
        top = rng.randint(0, 7 - height)
        center = rng.randint(1, 5)
        for row in range(height):
            half_width = row // 2 + 1
            left = max(0, center - half_width)
            right = min(6, center + half_width)
            image[top + row, left : right + 1] = 1.0

    def _draw_circle(self, image: np.ndarray, rng: random.Random) -> None:
        radius = rng.choice((1.4, 1.8, 2.2))
        center_x = rng.uniform(2.2, 3.8)
        center_y = rng.uniform(2.2, 3.8)
        for y in range(7):
            for x in range(7):
                if math.sqrt((x - center_x) ** 2 + (y - center_y) ** 2) <= radius:
                    image[y, x] = 1.0

    def _apply_noise(self, image: np.ndarray, rng: random.Random, index: int) -> None:
        if rng.random() < 0.6:
            x = rng.randrange(7)
            y = rng.randrange(7)
            image[y, x] = max(image[y, x], rng.choice((0.0, 1.0)))

        if rng.random() < 0.35:
            image[:] = np.roll(image, shift=rng.choice((-1, 1)), axis=rng.choice((0, 1)))

        noise_rng = np.random.default_rng(self.seed + index)
        image += rng.uniform(0.0, 0.08) * noise_rng.random((7, 7), dtype=np.float32)
        np.clip(image, 0.0, 1.0, out=image)


def prepare(seed: int = 42) -> torch.device:
    random.seed(seed)
    np.random.seed(seed)
    torch.manual_seed(seed)
    return torch.device("cuda" if torch.cuda.is_available() else "cpu")


def train(
    model: nn.Module,
    train_loader: DataLoader,
    valid_loader: DataLoader,
    epochs: int,
    learning_rate: float,
    device: torch.device,
) -> dict[str, list[float]]:
    criterion = nn.CrossEntropyLoss()
    optimizer = torch.optim.Adam(model.parameters(), lr=learning_rate)
    history = {
        "train_loss": [],
        "train_accuracy": [],
        "valid_loss": [],
        "valid_accuracy": [],
    }

    model.to(device)
    for epoch in range(epochs):
        train_loss, train_acc = _run_epoch(model, train_loader, criterion, device, optimizer)
        valid_loss, valid_acc = _run_epoch(model, valid_loader, criterion, device)

        history["train_loss"].append(train_loss)
        history["train_accuracy"].append(train_acc)
        history["valid_loss"].append(valid_loss)
        history["valid_accuracy"].append(valid_acc)

        print(
            f"epoch={epoch + 1}/{epochs} "
            f"train_loss={train_loss:.4f} train_acc={train_acc:.4f} "
            f"valid_loss={valid_loss:.4f} valid_acc={valid_acc:.4f}"
        )

    return history


def save_artifacts(
    model: nn.Module,
    model_name: str,
    history: dict[str, list[float]],
    metadata: dict[str, object],
) -> None:
    del history
    del metadata
    ARTIFACTS_DIR.mkdir(parents=True, exist_ok=True)
    state_dict = model.state_dict()
    torch.save(state_dict, ARTIFACTS_DIR / f"{model_name}.pt")
    export_weights(state_dict, model_name)


def export_weights(state_dict: dict[str, torch.Tensor], model_name: str) -> None:
    txt_path = ARTIFACTS_DIR / f"{model_name}.txt"
    bin_path = ARTIFACTS_DIR / f"{model_name}.bin"

    with txt_path.open("w", encoding="utf-8") as txt_file, bin_path.open("wb") as bin_file:
        for tensor_name, tensor in state_dict.items():
            flat = tensor.detach().cpu().to(torch.float32).contiguous().view(-1)
            values = flat.tolist()
            txt_file.write(f"# {tensor_name} shape={list(tensor.shape)}\n")
            txt_file.write(" ".join(f"{value:.6f}" for value in values))
            txt_file.write("\n")
            bin_file.write(flat.numpy().tobytes())


def _run_epoch(
    model: nn.Module,
    loader: DataLoader,
    criterion: nn.Module,
    device: torch.device,
    optimizer: torch.optim.Optimizer | None = None,
) -> tuple[float, float]:
    is_train = optimizer is not None
    model.train(is_train)

    total_loss = 0.0
    total_correct = 0
    total_samples = 0

    for inputs, targets in loader:
        inputs = inputs.to(device)
        targets = targets.to(device)

        if is_train:
            optimizer.zero_grad()

        with torch.set_grad_enabled(is_train):
            logits = model(inputs)
            loss = criterion(logits, targets)
            if is_train:
                loss.backward()
                optimizer.step()

        total_loss += loss.item() * targets.size(0)
        total_correct += (logits.argmax(dim=1) == targets).sum().item()
        total_samples += targets.size(0)

    return total_loss / total_samples, total_correct / total_samples
