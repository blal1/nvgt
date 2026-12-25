# Containers
In this documentation, we consider a container to be any generic class that has the primary purpose of storing more than one value.

Which one you need depends on how you want to reach the values:

* array: a list in a certain order, such as the enemies in a level or the items of a menu. You reach an item by its position, and you can add, remove and sort items. Looking for an item means checking one after another.
* dictionary: values under names, such as settings or prices. Finding a value by its key is fast no matter how many there are, but the keys have no order.
* grid: a rectangle of cells with an x and a y position, such as a game board or a tile map.

An array and a grid hold values of one type, which stands in the declaration, as in `string[] names` or `grid<int> board(8, 8)`. The values in one dictionary can have different types, so you have to say which type you expect when you read one.

If you know the names of all the values while writing your program, a class with one property for each is usually better than a dictionary, because the compiler notices when you misspell a name.

The article Strings, Arrays and Dictionaries in Practice in the manual shows inventories, sorted lists, maps and nested structures as complete programs.
