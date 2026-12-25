# Time and Timers in Games

## About this page
In an audio game, nearly everything is a question of time. A gun needs half a second between two shots. A zombie groans every few seconds. A rhythm game compares your key press with a beat, and a virtual pet is hungry when you come back the next morning. This page shows how to write all of this in NVGT.

It starts with a single timer and goes on to a clock that you can pause, slow down and test without waiting. Then come dates, daily rewards and time zones, and finally ways to measure how fast your program is. The last section is a complete small game.

The shorter programs print their results in the console, so that you can run them and read what happens. They contain the line `#pragma console` for this purpose. No program on this page needs a sound file.

You should know variables, loops, functions and classes. If you don't, read the Game Development Tutorial first.

## Two kinds of time
There are two different questions about time, and NVGT has different tools for them.

The first is: how much time has passed? This is the question behind cooldowns, movement and rhythm. The answer is usually a number of milliseconds. A millisecond is a thousandth of a second. You use the `timer` object or the function `ticks`.

The second is: what time is it? This is the question behind daily rewards, save dates and events at Christmas. The answer is a date and a time of day. You use `calendar`, `datetime` and `timestamp`.

Don't mix them up. The clock of the computer can be wrong, the player can change it, and in most countries it jumps by an hour twice a year. For a cooldown, that would be a disaster.

## The game loop and wait

### Why every loop needs wait
A game is a loop that runs until the player quits. In each round it reads the keys, updates the world and starts sounds. Each round should call `wait(5)`, for two reasons. While the program waits, the processor can do something else, so the fan stays quiet and the battery lasts longer. And `wait` is also the moment when the window receives key presses. A loop without it looks frozen to the player.

The number is the least time that a round takes. The real time is a little longer, because your own code needs time as well.

### Never count rounds
It is tempting to say: a round takes 5 milliseconds, so a second is 200 rounds. This goes wrong as soon as a round takes longer, for example because the computer is slow or because you loaded a sound. Your game would run at another speed on every computer.

Always ask the clock instead. This program walks for one second, twice, with very different loops. Both walkers arrive at about the same place, because their steps depend on the time and not on the number of rounds.

```nvgt
#pragma console

double walk(int wait_time, int&out rounds) {
	const double speed = 3; // Meters per second.
	double position = 0;
	rounds = 0;
	uint64 start = ticks();
	uint64 previous = start;
	while (previous - start < 1000) {
		wait(wait_time);
		uint64 now = ticks();
		int64 passed = now - previous;
		previous = now;
		position += speed * passed / 1000.0;
		rounds++;
	}
	return position;
}

void main() {
	int rounds;
	double position = walk(5, rounds);
	println("Fast loop: " + rounds + " rounds, " + round(position, 1) + " meters.");
	position = walk(50, rounds);
	println("Slow loop: " + rounds + " rounds, " + round(position, 1) + " meters.");
}
```

The important lines are the three after `wait`. `ticks()` returns the number of milliseconds since the program was started. We subtract the number from the round before, and know how long the last round took. The distance is the speed multiplied by that time. We divide by 1000.0 because the speed is given per second and the timer counts milliseconds. The point and the zero matter: `passed / 1000` with two whole numbers would be 0 in nearly every round.

You could also use a timer and restart it in each round. But a timer returns whole milliseconds. If a round takes 5.4 milliseconds, you would read 5 and throw away the rest, 200 times per second, and the walker would be noticeably slower in the fast loop. With `ticks()`, what is missing in one round appears in one of the next.

### Limit long rounds
What if a round takes three seconds, because the player dragged the window or the computer went to sleep? The walker would jump nine meters at once, possibly through a wall. Put a limit on the time of one round:

```nvgt
#pragma console

uint64 previous_ticks = ticks();
int64 frame_time() {
	uint64 now = ticks();
	int64 passed = now - previous_ticks;
	previous_ticks = now;
	return passed > 100 ? 100 : passed;
}

void main() {
	frame_time();
	wait(20);
	println("A normal round: " + frame_time());
	wait(700);
	println("A round that took far too long: " + frame_time());
}
```

The game then stands still for the rest of the time, which is what the player expects.

## Cooldowns

### A single cooldown
A cooldown is the time that must pass before something can be done again. The basic pattern is one timer and one comparison:

```nvgt
#pragma console

void main() {
	timer reload;
	reload.force(500); // The gun is loaded when the game starts.
	int shots = 0;
	timer total;
	while (total.elapsed < 1800) {
		wait(5);
		bool trigger = true; // In a game: key_down(KEY_SPACE)
		if (trigger and reload.elapsed >= 500) {
			reload.restart();
			shots++;
			println("Shot " + shots + " after " + total.elapsed + " milliseconds.");
		}
	}
}
```

There are four shots, right at the beginning and then about every half second. A new timer starts at 0, so without the call to `force`, the player couldn't shoot in the first half second of the game. This is a common small bug.

Look at the order of the two conditions, too. We first ask for the key and then for the timer. If you want a click for an attempt that comes too early, use `key_pressed` for the key and add an `else` for the empty gun.

### A class for many cooldowns
As soon as you have a sword, a spell and a potion, it is worth writing a class. This one works with a time that you hand over, instead of owning a timer. At first this looks like more work. The reason becomes clear in the section about pausing: if every object is told what time it is, one place decides how fast the time passes.

```nvgt
#pragma console

class cooldown {
	int64 length;
	int64 ready_at = 0;
	cooldown(int64 length) { this.length = length; }
	bool ready(int64 now) { return now >= ready_at; }
	int64 remaining(int64 now) { return ready(now) ? 0 : ready_at - now; }
	// Uses the ability if it is ready. Returns false if it isn't.
	bool use(int64 now) {
		if (!ready(now)) return false;
		ready_at = now + length;
		return true;
	}
}

void main() {
	cooldown sword(400);
	cooldown fireball(3000);
	int64[] moments = {0, 200, 400, 1000, 3000};
	for (uint i = 0; i < moments.length(); i++) {
		int64 now = moments[i];
		string text = "At " + now + ": ";
		text += sword.use(now) ? "sword hits, " : "sword not ready, ";
		if (fireball.use(now)) text += "fireball flies.";
		else text += "fireball needs " + round(fireball.remaining(now) / 1000.0, 1) + " more seconds.";
		println(text);
	}
}
```

The class doesn't count down. It stores the moment when the ability is ready again and compares. So nothing has to be updated in the loop, whether you have three cooldowns or three thousand.

In a real game, `now` is `ticks()` or the time of the game clock that we write later. In this program we made up the times, which means that you can check three seconds of game time at once, without waiting for them.

`remaining` is useful for speech. A sighted player sees an icon fill up. Give your players a key that says "fireball, 2 seconds", or play a soft sound at the moment when it becomes ready.

## Things that happen again and again

### Spawning at regular times
For an event that repeats, `tick` saves you a line. It returns true if the given time has passed, and in this case restarts the timer.

```nvgt
#pragma console

void main() {
	timer spawn;
	timer total;
	int zombies = 0;
	while (total.elapsed < 1100) {
		wait(5);
		if (spawn.tick(250)) {
			zombies++;
			println("Zombie " + zombies + " appears at " + total.elapsed + ".");
		}
	}
}
```

If you read the printed times carefully, you see that the zombies come a little late, and that the delay grows: perhaps 253, 508, 762. The loop only looks at the timer every few milliseconds, and `tick` starts again from 0 at the moment when we looked. The few milliseconds that were too many are forgotten each time. For zombies, nobody will ever notice. For music it is terrible, as we will see in the section about rhythm.

### Times that can't be predicted
Enemies that appear exactly every four seconds sound like a machine. Choose the next interval at random each time, and make the range smaller while the player gets better:

```nvgt
#pragma console

class spawner {
	int64 next = 0;
	int count = 0;
	// Returns true if an enemy must appear now.
	bool update(int64 now) {
		if (now < next) return false;
		count++;
		// It begins with 3 to 5 seconds and ends with 1 to 2.
		int shortest = int(clamp(3000 - count * 100, 1000, 3000));
		int longest = int(clamp(5000 - count * 150, 2000, 5000));
		next = now + random(shortest, longest);
		return true;
	}
}

void main() {
	spawner enemies;
	enemies.next = 2000; // Two quiet seconds at the start.
	int64 previous = 0;
	for (int64 now = 0; now <= 60000; now += 5) {
		if (!enemies.update(now)) continue;
		if (enemies.count % 5 == 1) println("Enemy " + enemies.count + " after a pause of " + (now - previous) + " milliseconds.");
		previous = now;
	}
	println(enemies.count + " enemies in the first minute.");
}
```

The same class is good for background sounds: an owl every 20 to 60 seconds makes a forest alive, an owl every 30 seconds makes it a clock.

### Catching up
Sometimes the number of repetitions matters. A poison that takes one point of health per second must take ten points in ten seconds, even if a round of the loop took two seconds. For this, collect the time and use it up in portions:

```nvgt
#pragma console

class poison {
	int64 collected = 0;
	int health = 20;
	void update(int64 passed) {
		collected += passed;
		while (collected >= 1000) {
			collected -= 1000;
			health--;
		}
	}
}

void main() {
	poison p;
	p.update(700);
	println("After 0.7 seconds: " + p.health);
	p.update(700);
	println("After 1.4 seconds: " + p.health);
	p.update(2600);
	println("After 4 seconds: " + p.health);
}
```

After 1.4 seconds, one point is gone and 400 milliseconds remain for the next portion. Nothing is lost. The same technique is used to run a physics world in steps of equal size.

## Rhythm

### Why tick isn't enough
A song at 120 beats per minute has one beat every 500 milliseconds. If you use `tick(500)` and lose 3 milliseconds per beat, you are 300 milliseconds late after 100 beats, more than half a beat. The player will say that your game can't count.

There are two cures. The first keeps the extra time: instead of `restart`, take off exactly one beat with `adjust`. The second calculates each beat from the beginning: beat number n is at n times 500. This program compares both with `tick`. It uses a short interval so that the difference shows quickly.

```nvgt
#pragma console

void main() {
	const int interval = 50;
	timer ticking, adjusted, total;
	int beats_ticking = 0, beats_adjusted = 0, beats_calculated = 0;
	while (total.elapsed < 3000) {
		wait(5);
		if (ticking.tick(interval)) beats_ticking++;
		if (adjusted.elapsed >= interval) {
			adjusted.adjust(-interval);
			beats_adjusted++;
		}
		beats_calculated = total.elapsed / interval;
	}
	println("tick: " + beats_ticking);
	println("adjust: " + beats_adjusted);
	println("calculated: " + beats_calculated);
}
```

In three seconds there should be 60 beats. The second and the third way find them, while `tick` misses some.

### Follow the music, not the timer
If a piece of music is playing, neither the timer nor the calculation is the best source. Music starts a moment after you call `play`, and it can stop for an instant if the computer is busy. What the player hears is the position of the sound. So ask the sound: its property `position` is the current position in milliseconds.

The next program creates a small drum loop with `tone_synth` and lets you tap along with the space bar. It opens a window and plays sound.

```nvgt
#include "speech.nvgt"

const double BEAT = 500; // 120 beats per minute.

// Returns how many milliseconds the time is away from the nearest beat. Negative means too early.
double beat_error(double position, double beat_length) {
	double beat = round(position / beat_length, 0);
	return position - beat * beat_length;
}

string judge(double error) {
	double distance = abs(error);
	if (distance <= 40) return "Perfect";
	if (distance <= 90) return error < 0 ? "Good, a little early" : "Good, a little late";
	return error < 0 ? "Early" : "Late";
}

sound@ make_drum_loop() {
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -10;
	for (int i = 0; i < 4; i++) {
		synth.freq_ms(i == 0 ? 220 : 110, 60);
		synth.rest_ms(BEAT); // A note does not move the position, so rest for the whole beat.
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Tap the beat");
	sound@ drums = make_drum_loop();
	if (@drums == null) {
		alert("Error", "The drum loop could not be created.");
		return;
	}
	speak("Tap space on every beat. Press escape to stop.");
	wait(3000);
	drums.play_looped();
	int taps = 0;
	double total = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(1);
		if (!key_pressed(KEY_SPACE)) continue;
		double error = beat_error(drums.position, BEAT);
		taps++;
		total += error;
		speak(judge(error), true);
	}
	if (taps > 0) alert("Result", "On average you were " + round(total / taps, 0) + " milliseconds away from the beat. A negative number means too early.");
}
```

`beat_error` divides the position by the length of a beat and rounds. That gives the number of the nearest beat, whether it is just over or just coming. Because it doesn't use the sound, you can test it alone: a position of 480 must give -20, and 1030 must give 30.

The average at the end is more than decoration. Between the moment when NVGT produces a sound and the moment when it reaches the ear, some time passes. With wireless headphones it can be a tenth of a second or more. A player who taps perfectly then always appears late. Good rhythm games measure this once, with a program like this one, store the average and subtract it from every error. Let your players do that calibration, and repeat it when they change their headphones.

The loop waits only 1 millisecond, since a wait of 5 would make every judgment up to 5 milliseconds less exact. For everything but rhythm games, 5 is fine.

## Many events: the timer queue
Suppose an opened chest creaks at once, the lid falls after 800 milliseconds, and a guard shouts after 3 seconds. You could write three timers and remember in variables what has already happened. The `timer_queue` does this for you. You give it a name, a function and a time, and it calls the function.

```nvgt
#pragma console

uint print_event(string id, string data) {
	println(data);
	return 0;
}

int bell_strokes = 0;
uint ring(string id, string data) {
	bell_strokes++;
	println("The bell rings, stroke " + bell_strokes + ".");
	return bell_strokes < 3 ? 300 : 0;
}

void main() {
	timer_queue events;
	events.set("creak", print_event, "The chest creaks.", 0);
	events.set("lid", print_event, "The lid falls shut.", 400);
	events.set("guard", print_event, "A guard shouts: who is there?", 900);
	events.set("bell", ring, "", 1200);
	timer total;
	bool escaped = false;
	while (events.size() > 0 and total.elapsed < 5000) {
		wait(5);
		events.loop();
		if (!escaped and total.elapsed >= 600) {
			escaped = true;
			if (events.delete("guard")) println("You slip out before the guard hears you.");
		}
	}
}
```

Three things are worth knowing:

* Nothing happens unless you call `loop` in your own loop. The functions run inside that call, so you don't need to protect your variables as you would with threads.
* The number that the function returns decides what comes next. 0 means that the event is over, or, for a repeating timer, that it goes on as before. Any other number calls the function again after that many milliseconds. The bell uses this to ring three times.
* Names are unique. If you set a timer with a name that exists already, you replace it. This is practical for "the shield ends in ten seconds": a second shield simply starts the ten seconds again.

The second argument of the function, `data`, is a text of your choice. With it, one function can serve many events, as `print_event` does.

## A clock that you control

### The problem with pausing
Your game has twenty timers and the player presses P. You can call `pause` on all twenty, and `resume` on all twenty afterwards. This works until the day you add a timer and forget it, and then a bomb explodes during the pause.

Slow motion is even worse, since a timer has no speed.

### One clock for the whole game
The solution is a clock of your own. In each round, you find out how much real time has passed and add it to the game time, unless the game is paused. If you want slow motion, you add only a part of it. Everything in your game asks this clock and nothing else.

```nvgt
#pragma console

class game_clock {
	double speed = 1; // 0.5 is half speed, 2 is double speed.
	bool paused = false;
	private double time = 0;
	private uint64 previous = ticks();
	int64 now { get const { return int64(time); } }
	// Call this once per round, before everything else.
	void update() {
		uint64 t = ticks();
		advance(t - previous);
		previous = t;
	}
	// Moves the clock by a number of real milliseconds. Useful by itself for tests.
	void advance(int64 passed) {
		if (paused or passed <= 0) return;
		if (passed > 100) passed = 100;
		time += passed * speed;
	}
}

class bomb {
	int64 explodes_at;
	bool exploded = false;
	bomb(int64 explodes_at) { this.explodes_at = explodes_at; }
	void update(game_clock@ clock) {
		if (exploded or clock.now < explodes_at) return;
		exploded = true;
		println("Boom, at game time " + clock.now + ".");
	}
}

void run(game_clock@ clock, bomb@ b, int real_milliseconds) {
	for (int i = 0; i < real_milliseconds; i += 10) {
		clock.advance(10);
		b.update(clock);
	}
	println(real_milliseconds + " real milliseconds later, the game time is " + clock.now + ".");
}

void main() {
	game_clock clock;
	bomb b(3000);
	println("Normal speed.");
	run(clock, b, 1000);
	println("Pause.");
	clock.paused = true;
	run(clock, b, 5000);
	clock.paused = false;
	println("Slow motion.");
	clock.speed = 0.25;
	run(clock, b, 4000);
	println("Normal speed again.");
	clock.speed = 1;
	run(clock, b, 1500);
}
```

The bomb is set to 3000 and explodes exactly there, although a pause of five seconds and four seconds of slow motion lie in between. It doesn't know about either of them.

In your game loop, call `clock.update()` after `wait` and then pass `clock.now` to everything that needs the time. The `cooldown` and `spawner` classes from this page already work that way. Use a second clock, or plain timers, for things that must go on during a pause, such as the menu.

`update` also contains the limit of 100 milliseconds per round that we discussed at the beginning. After a long interruption the game continues where it was.

### Sounds during a pause and in slow motion
The clock only changes numbers. Sounds go on playing by themselves, so you have to do two more things:

* When the game is paused, pause the sounds. If all sounds of the game world play through one `mixer`, or in one `sound_pool` with its `pause_all` and `resume_all`, that is a single call. Leave the speech and the menu sounds out of it.
* In slow motion, lower the `pitch` of the sounds. At pitch 50, a sound takes twice as long and is an octave lower, and everybody understands what is going on.

If you use a `timer_queue`, stop calling `loop` during the pause. When the pause is over, call `flush` once before the next `loop`. Without it, the queue would try to make up for the time of the pause, and several events would come much too early. With it, the pause is forgotten and all timers go on where they had stopped. A `timer_queue` knows no slow motion, though. For events that must slow down with the game, store the moment of the game clock, as the bomb does.

### Day and night
With a game clock, a day is only arithmetic. Decide how long a day of the game lasts in real time, and convert.

```nvgt
#pragma console

const int64 DAY_LENGTH = 20 * 60 * 1000; // A day in the game takes 20 real minutes.

// Returns the minute of the day, from 0 to 1439.
int minute_of_day(int64 now) { return int((now % DAY_LENGTH) * 1440 / DAY_LENGTH); }
int day_number(int64 now) { return int(now / DAY_LENGTH) + 1; }

string part_of_day(int minute) {
	int hour = minute / 60;
	if (hour < 5 or hour >= 22) return "night";
	if (hour < 8) return "dawn";
	if (hour < 18) return "day";
	return "evening";
}

string clock_text(int minute) { return (minute / 60) + ":" + format_int(minute % 60, "0", 2); }

void main() {
	string previous;
	for (int64 now = 0; now < DAY_LENGTH * 2; now += 1000) {
		int minute = minute_of_day(now);
		string part = part_of_day(minute);
		if (part == previous) continue;
		previous = part;
		println("Day " + day_number(now) + ", " + clock_text(minute) + ": " + part);
	}
}
```

The variable `previous` is the pattern for everything that should happen at a change. The rooster crows once, when the night turns into dawn, and not 200 times per second for the whole dawn.

For the background sound, two long loops, one with crickets and one with birds, are enough. Play both all the time and change their volumes gradually during dawn and evening. Hearing the morning come is one of those details that players remember.

If your day begins at midnight, the player starts in the dark. Add an offset to the time to begin at eight in the morning.

### Fading over time
Many effects are a value that moves from one number to another during a certain time: a volume, a pitch, the position of a door. The include tween.nvgt does this for you, with several forms of movement. For the volume of a sound, there are also the methods `set_fade_in_milliseconds`, which moves the volume, and `pause_fade_in_milliseconds`, which makes the sound quieter and then pauses it. Actions that must happen in a certain order over several seconds, such as a scene in a story, are the subject of task_scheduler.nvgt.

## Dates and the time of day

### Now
`calendar` is a date and time as the clock on the player's wall shows it. A new object contains the present moment.

```nvgt
#pragma console

void main() {
	calendar now;
	println("It is " + now.weekday_name + ", " + now.month_name + " " + now.day + ", " + now.year + ".");
	println("Time: " + now.format("%H:%M"));
	if (now.hour < 6) println("You should sleep.");
	if (now.month == 12 and now.day >= 24 and now.day <= 26) println("There is snow in the village today.");
	calendar birthday(now.year, 7, 14);
	calendar today(now.year, now.month, now.day);
	if (birthday < today) birthday.add_years(1);
	println("Days until the hero's birthday: " + today.diff_days(birthday));
}
```

Notice that the birthday is compared with `today`, which has the time 0:00, and not with `now`. Otherwise the birthday would be over at one second past midnight, and the program would announce the next one, a year away.

The object doesn't move on by itself. If you keep it for an hour, it still shows the old time, until you call `reset`.

The names of the months and days are English. The page Translating Your Game shows how to write dates in other languages. If you only need one number, there are also constants such as `DATE_YEAR` and `TIME_HOUR`.

### Saving a moment
To store a date in a saved game, don't store the text or the six numbers. Store the number of seconds since the beginning of 1970, which `TIME_STAMP` gives you. It is the same number everywhere in the world at the same moment, it is easy to compare, and any database or server understands it.

```nvgt
#pragma console

string describe(int64 seconds) {
	if (seconds < 60) return "less than a minute";
	if (seconds < 3600) return (seconds / 60) + " minutes";
	if (seconds < 86400) return (seconds / 3600) + " hours";
	return (seconds / 86400) + " days";
}

void main() {
	int64 now = int64(TIME_STAMP);
	int64 last_visit = now - 200000; // In a game, read this from the saved game.
	int64 away = now - last_visit;
	if (away < 0) away = 0; // The clock of the computer was set back.
	println("Welcome back. You were away for " + describe(away) + ".");
	// The garden grows one carrot every six hours, but it only has room for ten.
	int carrots = int(clamp(away / (6 * 3600), 0, 10));
	println("There are " + carrots + " carrots in your garden.");
}
```

A game that goes on while the player sleeps doesn't have to run at night. When the game starts, it calculates what would have happened. Always set a limit, here ten carrots. Otherwise somebody who comes back after a year, or who sets the clock forward by a year, owns all the carrots in the world.

To turn the number into a date again, write `calendar(datetime(timestamp(seconds * SECONDS)))`. A `timestamp` counts microseconds, millionths of a second, and the constant `SECONDS` is the number of them in one second.

### Daily rewards
"Come back every day for a present" sounds simple, but there is a trap. You could check whether 24 hours have passed since the last present. Then somebody who plays at 8:00 today and at 7:55 tomorrow gets nothing, and has to come a bit later every day. What people mean by "every day" is the date. So we number the days, and compare the numbers.

```nvgt
#pragma console

// Gives every date a number that is one higher than that of the day before.
int64 day_index(int year, int month, int day) {
	datetime midnight(year, month, day);
	return int64(midnight.timestamp) / DAYS;
}

int64 today_index() {
	calendar now;
	return day_index(now.year, now.month, now.day);
}

class daily_reward {
	int64 last_day = 0; // Save these two numbers.
	int streak = 0;
	// Returns the number of coins, or 0 if there is nothing today.
	int claim(int64 today) {
		if (today <= last_day) return 0;
		streak = today == last_day + 1 ? streak + 1 : 1;
		last_day = today;
		return 10 * int(clamp(streak, 1, 7));
	}
}

void main() {
	daily_reward reward;
	int64 monday = day_index(2026, 3, 30);
	int64[] visits = {monday, monday, monday + 1, monday + 2, monday + 5, monday + 4};
	for (uint i = 0; i < visits.length(); i++) {
		int coins = reward.claim(visits[i]);
		println("Day " + (visits[i] - monday) + ": " + coins + " coins, streak " + reward.streak);
	}
	println("Today has the number " + today_index() + ".");
}
```

The second visit on day 0 gives nothing. Days 1 and 2 continue the streak. After the gap, it starts again at 1.

The function `day_index` takes the date from the player's local calendar, but calculates with `datetime`, which knows no time zones and no daylight saving time. In a calendar with daylight saving time, one day in spring has only 23 hours, and a division by 24 hours can then give the wrong day.

The last visit shows what happens if the clock is set back: the number of the day is smaller than the last one, so there is no present, and the streak is kept. The test `today <= last_day` does both jobs, for a second visit and for a clock that goes backwards.

### Cheating with the clock
A player can set the clock forward, take the present, and set it forward again. On a computer that belongs to somebody else, you can't prevent this. In a game for one person, let them; they only cheat themselves. If players compete, the server must keep the time. It stores the day of the last present and decides alone.

Timers have a related topic. By default, a `timer` measures time with the clock of the system, because programs that make games run faster don't influence it. The price is that it jumps if the clock is changed during the game. A timer created with `timer t(false);` uses a counter that always goes forward evenly, whatever happens to the clock. `ticks()` uses that counter as well.

### Time zones
When it is noon in Paris, it is six in the morning in New York. As soon as your players live in different countries, "the tournament starts at eight" isn't enough. The usual solution is to write down times in UTC, the time that is the same for the whole world, and to convert them only when you say them to a player.

```nvgt
#pragma console

void main() {
	datetime start(2030, 6, 20, 18, 0, 0); // In UTC.
	calendar local(start);
	println("In UTC: " + start.format("%Y-%m-%d %H:%M"));
	println("For you: " + local.format("%Y-%m-%d %H:%M"));
	println("Your time zone is " + TIMEZONE_NAME + ". Hours ahead of UTC at the moment: " + TIMEZONE_OFFSET / 3600.0);

	datetime now;
	if (now < start) {
		timespan left = start - now;
		println("It starts in " + left.days + " days, " + left.hours + " hours and " + left.minutes + " minutes.");
	} else println("The tournament has already started.");
}
```

A `datetime` is always in UTC and a `calendar` is always local. If you create one from the other, the conversion happens by itself, including daylight saving time on that date.

For a message to players, "it starts in 3 hours and 20 minutes" is even better than a time. Nobody has to calculate, and nobody can get it wrong.

### Checking dates that somebody typed
If the player enters a birthday, ask `datetime_is_valid` before you create the object, because an impossible date such as February 30 throws an exception:

```nvgt
#pragma console

void main() {
	int[] days = {28, 29, 30};
	for (uint i = 0; i < days.length(); i++) {
		println("February " + days[i] + ", 2028: " + (datetime_is_valid(2028, 2, days[i]) ? "fine" : "there is no such day"));
	}
	println("February 2028 has " + datetime_days_of_month(2028, 2) + " days.");
}
```

## Measuring how fast your program is

### How long does it take?
If your game stutters, don't guess. Measure. For a function that takes a few milliseconds or more, a timer is enough. Most functions are much faster, so repeat them, and count in microseconds:

```nvgt
#pragma console

string join_with_plus() {
	string text;
	for (int i = 0; i < 2000; i++) text += "step ";
	return text;
}

string join_with_array() {
	string[] parts;
	for (int i = 0; i < 2000; i++) parts.insert_last("step ");
	return join(parts, "");
}

funcdef string text_maker();

double measure(text_maker@ f) {
	const int repeats = 50;
	f(); // The first call can be slower, so it doesn't count.
	uint64 start = microticks();
	for (int i = 0; i < repeats; i++) f();
	return double(microticks() - start) / repeats;
}

void main() {
	println("With plus: " + round(measure(join_with_plus), 1) + " microseconds.");
	println("With an array: " + round(measure(join_with_array), 1) + " microseconds.");
}
```

Run it several times. The numbers change a little each time, because other programs use the processor too. A difference of ten percent means nothing. A factor of two or ten does.

Many programmers expect the array to win here, because this is so in some other languages. On the computer where this page was written, the plus sign was more than twice as fast. That is the point of measuring: it takes a minute, and an opinion isn't needed.

### Which round was slow?
In a game, the average isn't what players notice. They notice the single round that took 200 milliseconds, when a sound stops for a moment. So remember the worst round:

```nvgt
#pragma console

class loop_meter {
	int64 longest = 0;
	int rounds = 0;
	int slow = 0;
	private uint64 previous = 0;
	void round_done() {
		uint64 now = ticks();
		if (previous != 0) {
			int64 passed = now - previous;
			rounds++;
			if (passed > longest) longest = passed;
			if (passed > 30) slow++;
		}
		previous = now;
	}
}

void main() {
	loop_meter meter;
	for (int i = 0; i < 100; i++) {
		wait(5);
		if (i == 50) wait(120); // Something heavy, such as loading a level.
		meter.round_done();
	}
	println(meter.rounds + " rounds, the longest took " + meter.longest + " milliseconds, " + meter.slow + " were slow.");
}
```

Speak these numbers when a secret key is pressed, and ask your testers to press it when the game feels wrong. If you want to know which function is responsible, use the profiler with `start_profiling` and `generate_profile`. The Performance Optimization Guide tells you what to do then.

## Mistakes that are easy to make
* The variable is an `int` and holds the result of `ticks()` or a date in milliseconds. Use `uint64` or `int64`. Seconds since 1970 also belong in an `int64`.
* The timer is created inside the loop. It then starts again in every round and never reaches its time.
* The comparison is `==`. A timer that is asked every 5 milliseconds goes from 498 to 503, and is never equal to 500. Always write `>=`.
* The timer is never restarted, so what should happen once per second happens in each round after the first second.
* A long `wait`, such as `wait(3000)`, is used for a pause in the story. The player can't quit, skip or do anything during this time. Go on with the loop and watch a timer.
* Two whole numbers are divided. `passed / 1000` is 0 for everything below a second. Write `passed / 1000.0`.
* `tick` is used for music, or a date is used for a cooldown.

## A complete game: The Lighthouse
In this small game, you keep the lamp of a lighthouse burning for one night. The oil runs out steadily. Space fills up some oil, but the pump needs two seconds after each use. Ships come at random times, and if the lamp is out when a ship reaches the coast, it runs aground. Three wrecks, and the game is over. Press T for the time, O for the oil, P to pause, and Escape to quit.

It uses most ideas of this page: a game clock with a pause, a cooldown, a random spawner, a day that is calculated, and a value that sinks with the time.

The class `lighthouse` contains all rules, and it doesn't know anything about the keyboard, the speech or the real time. It collects its messages in an array, and `main` speaks them. We will make use of this in a moment.

```nvgt
#include "speech.nvgt"

const int64 NIGHT = 180000; // The night takes three minutes.
const int64 PUMP_PAUSE = 2000;
const int64 WARNING = 6000; // This long before it arrives, a ship is heard.

class lighthouse {
	int64 now = 0;
	double oil = 60; // Percent. One percent burns in half a second.
	int64 pump_ready_at = 0;
	int64 next_ship = 8000;
	int64 ship_arrives = -1; // -1 means that there is no ship.
	int saved = 0;
	int wrecks = 0;
	bool dark = false;
	string[] messages;

	bool over { get const { return wrecks >= 3 or now >= NIGHT; } }

	// The night goes from nine in the evening to six in the morning.
	string time_text {
		get const {
			int minute = int(now * 540 / NIGHT) + 21 * 60;
			minute %= 1440;
			return (minute / 60) + ":" + format_int(minute % 60, "0", 2);
		}
	}

	bool pump() {
		if (over or now < pump_ready_at) return false;
		pump_ready_at = now + PUMP_PAUSE;
		oil = clamp(oil + 8, 0, 100);
		if (dark) {
			dark = false;
			messages.insert_last("The lamp burns again.");
		}
		return true;
	}

	void update(int64 passed) {
		if (over) return;
		now += passed;
		oil = clamp(oil - passed / 500.0, 0, 100);
		if (oil == 0 and !dark) {
			dark = true;
			messages.insert_last("The lamp is out!");
		}
		if (ship_arrives < 0 and now >= next_ship) {
			ship_arrives = now + WARNING;
			messages.insert_last("A ship is coming.");
		}
		if (ship_arrives >= 0 and now >= ship_arrives) {
			ship_arrives = -1;
			next_ship = now + random(4000, 12000);
			if (dark) {
				wrecks++;
				messages.insert_last("The ship runs aground. Wrecks: " + wrecks);
			} else {
				saved++;
				messages.insert_last("The ship passes safely.");
			}
		}
		if (now >= NIGHT) messages.insert_last("The sun rises. You saved " + saved + (saved == 1 ? " ship." : " ships."));
		else if (wrecks >= 3) messages.insert_last("Three wrecks. You are dismissed. Ships saved: " + saved);
	}
}

sound@ make_tone(double frequency, int length) {
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -12;
	synth.freq_ms(frequency, length);
	return synth.write_wave_sound();
}

void main() {
	show_window("The Lighthouse");
	sound@ pump_sound = make_tone(160, 150);
	sound@ empty_sound = make_tone(80, 80);
	speak("Keep the lamp burning until the morning. Space pumps oil. Press T for the time, O for the oil, P to pause.");
	lighthouse game;
	uint64 previous = ticks();
	bool paused = false;
	while (!game.over) {
		wait(5);
		uint64 now = ticks();
		int64 passed = now - previous;
		previous = now;
		if (passed > 100) passed = 100;
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_pressed(KEY_P)) {
			paused = !paused;
			speak(paused ? "Paused" : "Go on");
		}
		if (key_pressed(KEY_T)) speak(game.time_text);
		if (key_pressed(KEY_O)) speak(round(game.oil, 0) + " percent oil");
		if (paused) continue;
		if (key_pressed(KEY_SPACE)) {
			sound@ s = game.pump() ? pump_sound : empty_sound;
			if (@s != null) {
				s.stop();
				s.seek(0);
				s.play();
			}
		}
		game.update(passed);
		for (uint i = 0; i < game.messages.length(); i++) speak(game.messages[i], false);
		game.messages.resize(0);
	}
	wait(4000); // Leave time for the last message.
}
```

Read `update` from the top. First the time moves on, then the oil sinks by the part that burned in this time, and then three questions follow: is the lamp out, does a new ship appear, does a ship arrive? Each question compares a stored moment with `now`. Nowhere does anything count down, and nowhere does the code need to know whether the game was paused.

The variable `dark` makes sure that "The lamp is out!" is said once, at the change, as with day and night before.

The pump gives 8 percent every 2 seconds, and 4 percent burn in the same time. So a player who pumps without a break wins easily, and one who forgets it for half a minute is in trouble. If you want a harder game, let the oil burn faster in the second half of the night, or give the player something else to do in between. Repairing a window, for example, could take ten seconds without the pump.

### Testing a whole night in no time
A night takes three minutes. If you had to play it after every change, you would soon stop testing. But the class only knows the time that `update` tells it, so a program can play a night in a few milliseconds. Put the class and its three constants into a file of their own, include it in the game and in a test such as this one. Here, the class is repeated in a shorter form, so that the program runs by itself:

```nvgt
#pragma console

class lamp {
	int64 now = 0;
	double oil = 60;
	int64 pump_ready_at = 0;
	int64 dark_time = 0;
	void pump() {
		if (now < pump_ready_at) return;
		pump_ready_at = now + 2000;
		oil = clamp(oil + 8, 0, 100);
	}
	void update(int64 passed) {
		now += passed;
		oil = clamp(oil - passed / 500.0, 0, 100);
		if (oil == 0) dark_time += passed;
	}
}

// Plays a night with a player who pumps every so many milliseconds, and returns the seconds without light.
double play(int64 pump_every) {
	lamp l;
	int64 next = pump_every;
	while (l.now < 180000) {
		l.update(5);
		if (l.now >= next) {
			l.pump();
			next += pump_every;
		}
	}
	return l.dark_time / 1000.0;
}

void main() {
	int[] players = {2000, 4000, 5000, 6000, 10000};
	for (uint i = 0; i < players.length(); i++)
		println("Pumping every " + players[i] / 1000 + " seconds: dark for " + round(play(players[i]), 1) + " seconds.");
}
```

The result tells you more about the difficulty than an hour of playing: up to one pump every four seconds the lamp never goes out, and from there on it gets dark quickly. Now you can change a number and see at once what it does.

## Where to go next
* `timer`, `timer_queue`, `calendar`, `datetime`, `timestamp` and `timespan` are described method by method in the reference.
* tween.nvgt moves values over time, task_scheduler.nvgt runs steps one after another, and state_machine.nvgt helps when a character behaves differently from one moment to the next.
* Data Files and Databases shows how to save the dates and numbers of this page.
