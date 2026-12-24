# add_days, add_hours, add_minutes, add_months, add_seconds and add_years
Move the calendar forward or backward in time.

1. `bool calendar::add_days(int amount);`
2. `bool calendar::add_hours(int amount);`
3. `bool calendar::add_minutes(int amount);`
4. `bool calendar::add_seconds(int amount);`
5. `bool calendar::add_months(int amount);`
6. `bool calendar::add_years(int amount);`

## Arguments:
* int amount: how many days, hours, minutes, seconds, months or years to add. A negative amount subtracts.

## Returns:
bool: true if the calendar was changed, false if amount is 0.

## Remarks:
The other parts of the date adjust as needed, so adding 7 days to the 28th of December gives the 4th of January of the next year.

Days, hours, minutes and seconds are fixed lengths of time. A day is always 24 hours, so if daylight saving time begins or ends in between, the hour on the clock is different afterwards.

Months and years are not fixed lengths. They keep the time of day and the day of the month. If the new month is too short for that day, the last day of the month is used instead: one month after January 31 is February 28, or February 29 in a leap year, and one year after February 29 is February 28. This differs from BGT, where adding a year to February 29 resulted in March 1.

Because of that, going forward and back again by the same number of months doesn't always return to the day you started from.

An exception is thrown if the result falls outside of the years that the class supports.

## Example:
```NVGT
void main() {
	calendar c(2024, 1, 31, 9, 0);
	c.add_months(1);
	alert("One month after January 31, 2024", c.format("%B %e, %Y at %H:%M")); // February 29, 2024 at 09:00
	c.add_days(-7);
	alert("A week before that", c.format("%B %e, %Y at %H:%M")); // February 22, 2024 at 09:00
	// A daily reward that can be collected again after 20 hours.
	calendar next_reward;
	next_reward.add_hours(20);
	calendar now;
	alert("Reward", now >= next_reward ? "Your reward is ready!" : "Come back on " + next_reward.weekday_name + " at " + next_reward.format("%H:%M"));
}
```
