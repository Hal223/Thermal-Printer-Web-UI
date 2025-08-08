# Save this file as: img2bmp.py

import sys
import argparse
from PIL import Image, ImageOps

def convert_image_to_arduino(image_path, paper_width, content_width, crop_pixels):
    """
    Opens, crops, resizes, centers, inverts, and converts an image to an
    Arduino C++ byte array.
    """
    try:
        img = Image.open(image_path)

        # 1. --- Crop Edges (New) ---
        if crop_pixels > 0:
            orig_w, orig_h = img.size
            if (crop_pixels * 2) >= orig_w or (crop_pixels * 2) >= orig_h:
                return "❌ Error: Crop amount is larger than the image itself."
            crop_box = (crop_pixels, crop_pixels, orig_w - crop_pixels, orig_h - crop_pixels)
            img = img.crop(crop_box)
            
        # 2. --- Resize Content ---
        # Resize the (potentially cropped) image to the desired content width.
        w_percent = (content_width / float(img.size[0]))
        h_size = int((float(img.size[1]) * float(w_percent)))
        img = img.resize((content_width, h_size), Image.Resampling.LANCZOS)
        
        # 3. --- Create Centered Canvas (New) ---
        # Create a new blank canvas with the full paper width.
        # The background is white ('L' mode, 255) to start.
        canvas = Image.new('L', (paper_width, h_size), 255)
        
        # Calculate the top-left corner to paste the image for centering.
        x_offset = (paper_width - content_width) // 2
        canvas.paste(img, (x_offset, 0))

        # 4. --- Convert, Invert, and Auto-Crop ---
        # Process the entire canvas now.
        canvas = canvas.convert('1', dither=Image.Dither.FLOYDSTEINBERG)
        canvas = ImageOps.invert(canvas)
        
        # (Auto-cropping logic remains the same, but now operates on the canvas)
        width, height = canvas.size
        pixels = list(canvas.getdata())
        last_non_blank_row = -1
        for y in range(height - 1, -1, -1):
            row_pixels = pixels[y * width : (y + 1) * width]
            if 255 in row_pixels:
                last_non_blank_row = y
                break
        
        if last_non_blank_row != -1:
            canvas = canvas.crop((0, 0, width, last_non_blank_row + 1))

        # 5. --- Generate C++ Code ---
        final_width, final_height = canvas.size
        final_pixels = canvas.tobytes()
        
        output_str = f"// Image: {image_path} (Cropped by {crop_pixels}px)\n"
        output_str += f"// Content: {content_width}px wide on {paper_width}px paper\n"
        output_str += f"#define IMAGE_WIDTH  {final_width}\n"
        output_str += f"#define IMAGE_HEIGHT {final_height}\n\n"
        output_str += "static const uint8_t PROGMEM image_data[] = {\n"

        line_bytes = []
        for i, byte in enumerate(final_pixels):
            line_bytes.append(f"0x{byte:02X}")
            if len(line_bytes) == 12 or i == len(final_pixels) - 1:
                output_str += "  " + ", ".join(line_bytes) + ",\n"
                line_bytes = []
        
        output_str = output_str.rstrip(",\n") + "\n};"
        return output_str

    except FileNotFoundError:
        return f"❌ Error: The file '{image_path}' was not found."
    except Exception as e:
        return f"An error occurred: {e}"

if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Convert an image to a centered and cropped Arduino byte array."
    )
    parser.add_argument("image", help="Path to the input image file.")
    parser.add_argument("paper_width", type=int, help="Total pixel width of the thermal paper (e.g., 384 or 576).")
    parser.add_argument("content_width", type=int, help="Desired width of the image content after resizing.")
    parser.add_argument("--crop", type=int, default=0, help="Pixels to crop from all four edges of the source image.")
    
    args = parser.parse_args()
    
    if args.content_width > args.paper_width:
        print("❌ Error: Content width cannot be greater than paper width.")
        sys.exit(1)

    arduino_code = convert_image_to_arduino(args.image, args.paper_width, args.content_width, args.crop)
    print(arduino_code)