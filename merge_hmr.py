import cv2
import numpy as np
import sys
import getopt

optlist, args = getopt.getopt(sys.argv[1:], "h")

for opt, val in optlist:
    match opt:
        case '-h':
            print(
                "Usage:\n"
                "python combine_hmr.py -h\n"
                "python combine_hmr.py path/to/height path/to/metallic path/to/roughness path/to/output\n"
                "python combine_hmr.py path/to/material"
            )
            exit()


def get_image(path):
    img = cv2.imread(path, cv2.IMREAD_ANYDEPTH)
    if len(img.shape) >= 3 and img.shape[2] > 3:
        img = img[:,:,:3]
    if img.dtype == np.uint8:
        img = img * (65535.0/255.0)
        img = img.astype(np.uint16)
    # print(path, img.dtype, img.shape)
    return img

if len(args) == 4:
    height = get_image(args[0])
    metallic = get_image(args[1])
    roughness = get_image(args[2])
    combined = cv2.merge((roughness, metallic, height))
    cv2.imwrite(args[3], combined)

elif len(args) == 1:
    height = get_image(args[0] + "/height.png")
    metallic = get_image(args[0] + "/metallic.png")
    roughness = get_image(args[0] + "/roughness.png")
    combined = cv2.merge((roughness, metallic, height))
    cv2.imwrite(args[0] + "/hmr.png", combined)

else:
    raise ValueError("Invalid number of arguments.")