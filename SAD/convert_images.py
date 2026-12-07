import numpy as np
from PIL import Image


# ============================================================
# Configuration
# ============================================================

LEFT_IMAGE  = r"SAD\\left.ppm"
RIGHT_IMAGE = r"SAD\\right.ppm"

LEFT_HEADER  = "SAD\\software\\app\\left_image.h"
RIGHT_HEADER = "SAD\software\\app\\right_image.h"


# ============================================================
# RGB -> Grayscale
# Same coefficients as your original Python algorithm
# ============================================================

def rgb2gray(image):
    image = np.asarray(image)

    if image.ndim == 3:
        gray = np.dot(
            image[..., :3],
            [0.2989, 0.5870, 0.1140]
        )
    else:
        gray = image

    return np.clip(gray, 0, 255).astype(np.uint8)


# ============================================================
# Load image
# ============================================================

def load_grayscale(filename):

    print(f"Loading: {filename}")

    image = Image.open(filename)
    image = np.asarray(image)

    print(f"Original shape: {image.shape}")
    print(f"Original dtype: {image.dtype}")

    gray = rgb2gray(image)

    print(f"Grayscale shape: {gray.shape}")
    print(f"Grayscale dtype: {gray.dtype}")

    return gray


# ============================================================
# Write C header
# ============================================================

def write_header(filename, array, variable_name):

    height, width = array.shape

    with open(filename, "w") as f:

        f.write("#ifndef IMAGE_DATA_H\n")
        f.write("#define IMAGE_DATA_H\n\n")

        f.write("#include <stdint.h>\n\n")

        f.write(f"#define IMAGE_WIDTH  {width}\n")
        f.write(f"#define IMAGE_HEIGHT {height}\n")
        f.write(f"#define IMAGE_SIZE   ({width} * {height})\n\n")

        f.write(
            f"static const uint8_t {variable_name}"
            f"[IMAGE_SIZE] = {{\n"
        )

        # 16 pixels per line
        for i in range(0, array.size, 16):

            values = array.flat[i:i + 16]

            f.write("    ")

            f.write(
                ", ".join(str(int(v)) for v in values)
            )

            if i + 16 < array.size:
                f.write(",")

            f.write("\n")

        f.write("};\n\n")
        f.write("#endif\n")

    print(f"Created: {filename}")


# ============================================================
# Main
# ============================================================

def main():

    left = load_grayscale(LEFT_IMAGE)
    right = load_grayscale(RIGHT_IMAGE)

    # Check that stereo images have the same dimensions
    if left.shape != right.shape:
        raise ValueError(
            f"Image size mismatch: "
            f"left={left.shape}, right={right.shape}"
        )

    height, width = left.shape

    print("\n========================================")
    print(" Stereo Image -> C Header Converter")
    print("========================================")
    print(f"Width  : {width}")
    print(f"Height : {height}")
    print(f"Pixels : {width * height}")

    write_header(
        LEFT_HEADER,
        left,
        "left_image"
    )

    write_header(
        RIGHT_HEADER,
        right,
        "right_image"
    )

    print("\nConversion complete.")


if __name__ == "__main__":
    main()