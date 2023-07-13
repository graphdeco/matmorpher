import cv2
import numpy as np
import sys
import getopt

optlist, args = getopt.getopt(sys.argv[1:], "h")

img = cv2.imread(args[0], cv2.IMREAD_ANYDEPTH | cv2.IMREAD_ANYCOLOR)
if len(img.shape) >= 3 and img.shape[2] > 3:
    img = img[:,:,:3]
print(img.shape)
# cv2.imshow("Image", img)
# cv2.waitKey(0)
# cv2.destroyAllWindows()

cv2.imwrite(args[0], img)