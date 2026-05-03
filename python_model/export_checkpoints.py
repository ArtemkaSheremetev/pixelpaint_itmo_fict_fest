from __future__ import annotations

import torch

try:
    from common import ARTIFACTS_DIR, export_weights
except ModuleNotFoundError:
    from python_model.common import ARTIFACTS_DIR, export_weights


def main() -> None:
    for checkpoint_path in sorted(ARTIFACTS_DIR.glob("*.pt")):
        state_dict = torch.load(checkpoint_path, map_location="cpu")
        model_name = checkpoint_path.stem
        export_weights(state_dict, model_name)
        print(f"exported {model_name}")


if __name__ == "__main__":
    main()
