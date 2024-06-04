import cv2
import numpy as np
import os
import argparse
from pathlib import Path

def remove_alpha(img: np.ndarray):
    if len(img.shape) >= 3 and img.shape[2] > 3:
        img = img[:,:,:3]
        return img, True
    return img, False

def load_image(img_path: Path):
    img = cv2.imread(str(img_path), cv2.IMREAD_ANYDEPTH)
    return img

def save_image(img: np.ndarray, img_path: Path):
    cv2.imwrite(str(img_path), img)

def rescale_bits(img: np.ndarray):
    if img.dtype == np.uint8:
        img = img * (65535.0/255.0)
        img = img.astype(np.uint16)
    return img

def merge_hmr(height: np.ndarray, metallic: np.ndarray, roughness: np.ndarray):
    # merge order is BGR
    merged = cv2.merge((
        rescale_bits(roughness), rescale_bits(metallic), rescale_bits(height)
    ))
    return merged

def prepare_material(mat_path: Path):
    if not mat_path.exists():
        raise FileNotFoundError(f"Folder {mat_path} not found.")
    
    required = {
        "color.png",
        "height.png",
        "metallic.png",
        "normal.png",
        "roughness.png"
    }
    filenames = set()
    for entry in os.scandir(mat_path):
        if entry.is_file():
            filenames.add(entry.name)
    if not required.issubset(filenames):
        missing = required - filenames
        raise FileNotFoundError(
            f"Material at {mat_path} missing required texture files: {missing}"
        )

    # Load images and remove alpha
    imgs = dict()
    for img_name in required:
        img_path = mat_path / img_name
        img = load_image(img_path)
        img, rm_alpha = remove_alpha(img)
        if rm_alpha:
            response = input(f"Removing alpha of {img_path}, "
                             "proceed? ([y]/n): ")
            if response.lower() == "n":
                exit()
            else:
                save_image(img, img_path)
        imgs[img_name] = img

    if "hmr.png" not in filenames:
        hmr = merge_hmr(imgs["height.png"], imgs["metallic.png"], imgs["roughness.png"])
        save_image(hmr, mat_path / "hmr.png")
        print("Merged height, mettalic and roughness into hmr.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        prog="prepare",
        description="Prepares material folders for MatMorpher")
    parser.add_argument("materials", metavar="MATERIAL", nargs="+",
                        help="List of materials folder paths")

    args = parser.parse_args()

    for path in args.materials:
        prepare_material(Path(path))