# week
Get the number of the week within the year.

`int calendar::week(int first_day_of_week = 1) const;`

## Arguments:
* int first_day_of_week = 1: the day on which a week begins, 0 for Sunday or 1 for Monday. Other values have undefined results.

## Returns:
int: the week number, from 0 to 53.

## Remarks:
Week 1 is the week that contains January 4th. The days before it belong to week 0.

## Example:
```NVGT
void main() {
	calendar c(2016, 9, 17);
	alert("Week", c.week()); // 37
}
```
