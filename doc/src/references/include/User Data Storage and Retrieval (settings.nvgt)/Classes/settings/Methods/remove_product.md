# remove_product
Deletes the settings file and the folder of the current product.

`bool settings::remove_product();`

## Returns:
bool: true on success, false if the object isn't active or something could not be deleted.

## Remarks:
The folder of the product is deleted with everything in it, so keep nothing else there if you use this method. The folder of the company is deleted as well if nothing else, such as another product, remains in it.
