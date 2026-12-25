# create_surface
Create a new, blank graphic.

`graphic@ create_surface(int width, int height, pixel_format pixel_format);`

## Arguments:
* int width: the width of the image in pixels.
* int height: the height of the image in pixels.
* pixel_format pixel_format: how the pixels are stored, such as PIXELFORMAT_ARGB8888 for an image with transparency.

## Returns:
graphic@: the new image, or null if the size is negative or the format is PIXELFORMAT_UNKNOWN.

## Remarks:
See the graphic class for an example.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	graphic@ image = create_surface(64, 32, PIXELFORMAT_ARGB8888);
	if (image is null) return;
	alert("Graphic", image.width + " by " + image.height + " pixels"); // 64 by 32 pixels
	if (create_surface(-1, 32, PIXELFORMAT_ARGB8888) is null) alert("Graphic", "The size can't be negative.");
}
```
