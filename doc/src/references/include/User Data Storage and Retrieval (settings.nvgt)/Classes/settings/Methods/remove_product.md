# remove_product
Deletes the settings file and the folder of the current product.

`bool settings::remove_product();`

## Returns:
bool: true on success, false if the object isn't active or something could not be deleted.

## Remarks:
Keep nothing else in the folder of the product if you use this method, because everything in it may be deleted. If `has_other_products()` returns true, the method tries to delete the company folder instead, so don't use it on other platforms than Windows if you have several products.
