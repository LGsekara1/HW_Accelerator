import numpy as np
import matplotlib.pyplot as plt
import time

def rgb2gray(rgb):
    return np.dot(rgb[...,:3], [0.2989, 0.5870, 0.1140])

def compute_sad_disparity(left_img, right_img, block_size, max_disparity):
    h, w = left_img.shape
    half_block = block_size // 2
    
    # Initialize disparity map
    disparity_map = np.zeros((h, w))
    
  
    for y in range(half_block, h - half_block):
        for x in range(half_block + max_disparity, w - half_block):
            best_sad = float('inf')
            best_disparity = 0
            
            # The block from the left image
            left_block = left_img[y - half_block : y + half_block + 1,
                                  x - half_block : x + half_block + 1]
            
            # Search for the best match in the right image along the epipolar line
            for d in range(max_disparity):
                # The block from the right image
                right_block = right_img[y - half_block : y + half_block + 1,
                                        x - d - half_block : x - d + half_block + 1]
                
                # Compute the Sum of Absolute Differences (SAD)
                sad = np.sum(np.abs(left_block - right_block))
                
                if sad < best_sad:
                    best_sad = sad
                    best_disparity = d
            
            disparity_map[y, x] = best_disparity
            
    return disparity_map

def main():
    # Load images
    print("Loading images...")
    try:
        left_img = plt.imread('SAD\\left.ppm')
        right_img = plt.imread('SAD\\right.ppm')
    except Exception as e:
        print(f"Error loading images: {e}")
        print("Please ensure 'left.ppm' and 'right.ppm' are present in the directory.")
        return
    
    # Scale pixel values to 0-1 if not already, or 0-255.
    if left_img.dtype != np.float32 and left_img.dtype != np.float64:
        left_img = left_img.astype(np.float32) / 255.0
        right_img = right_img.astype(np.float32) / 255.0

    # Convert to grayscale if they are RGB
    if len(left_img.shape) == 3:
        left_img = rgb2gray(left_img)
    if len(right_img.shape) == 3:
        right_img = rgb2gray(right_img)
        
    # Parameters
    block_size = 5
    max_disparity = 40
    
    print(f"Computing disparity map using SAD...")
    print(f"Image size: {left_img.shape}, Block size: {block_size}, Max disparity: {max_disparity}")
    
    start_time = time.time()
    disparity_map = compute_sad_disparity(left_img, right_img, block_size, max_disparity)
    print(f"Computation complete in {time.time() - start_time:.2f} seconds.")
    
    # Display the results
    plt.figure(figsize=(15, 5))
    
    plt.subplot(1, 3, 1)
    plt.title('Left Image')
    plt.imshow(left_img, cmap='gray')
    plt.axis('off')
    
    plt.subplot(1, 3, 2)
    plt.title('Right Image')
    plt.imshow(right_img, cmap='gray')
    plt.axis('off')
    
    plt.subplot(1, 3, 3)
    plt.title(f'Disparity Map\n(Block Size={block_size}, Max Disparity={max_disparity})')
    plt.imshow(disparity_map, cmap='jet')
    plt.colorbar(fraction=0.046, pad=0.04)
    plt.axis('off')
    
    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    main()

