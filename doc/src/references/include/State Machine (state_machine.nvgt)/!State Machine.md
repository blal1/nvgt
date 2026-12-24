# State Machine (state_machine.nvgt)
This include provides the `state_machine` class, for anything that is always in exactly one of several states, such as an enemy that patrols, chases and attacks, or a game that shows a menu, runs and is paused. Each state has a name and up to three callbacks: one when the state is entered, one for every update, and one when it is left.

## Example
```NVGT
#include "state_machine.nvgt"

int distance = 10;

void patrol(state_machine@ m) { distance -= 3; }
void start_chase(state_machine@ m) { println("The guard saw you while in the state " + m.previous + "."); }
void chase(state_machine@ m) {
	distance--;
	if (distance <= 0) m.change("attack");
}
void attack(state_machine@ m) { println("The guard attacks!"); }
bool is_near(state_machine@ m) { return distance < 5; }

void main() {
	state_machine guard;
	guard.add_state("patrol", patrol);
	guard.add_state("chase", chase, start_chase);
	guard.add_state("attack", null, attack);
	guard.add_transition("patrol", "chase", is_near);
	guard.change("patrol");
	while (guard.current != "attack") {
		wait(5);
		guard.update();
	}
}
```

## Callbacks
* `funcdef void state_callback(state_machine@ machine);` is called when a state is entered, updated or left.
* `funcdef bool state_condition(state_machine@ machine);` returns true if a transition should be followed.

Methods of an object can be used as well, for example `state_callback(this.patrol)`.

## Methods
* `bool add_state(const string&in name, state_callback@ update = null, state_callback@ enter = null, state_callback@ exit = null);` Adds a state. Returns false if the name is empty or already used.
* `bool exists(const string&in name) const;` Returns true if there is a state with that name.
* `bool add_transition(const string&in from, const string&in to, state_condition@ condition);` Changes from one state to another as soon as the condition is met during an update. If `from` is empty, the transition applies to every state except `to`. Returns false if a state doesn't exist or the condition is null.
* `bool change(const string&in name);` Leaves the current state and enters another one. Changing to the current state leaves it and enters it again. Returns false if the state doesn't exist.
* `void stop();` Leaves the current state without entering another one.
* `bool update();` Call this in your main loop. It follows the first transition whose condition is met, in the order they were added, and then calls the update callback of the state that is current. Returns false if there is no current state.

## Properties
* `string current` (read-only): the name of the current state, empty before the first change and after `stop()`.
* `string previous` (read-only): the name of the state before that.
* `string next` (read-only): the state that is about to be entered, only set in exit callbacks.
* `uint64 elapsed` (read-only): the milliseconds since the current state was entered.
* `dictionary user`: free storage for your own data.

## Remarks
A new machine isn't in any state. Call `change()` once everything has been added.

If a callback calls `change()` or `stop()`, this takes effect once the callback has returned. When an exit callback does so, it replaces the destination, and the exit callback isn't called a second time.

Two states whose enter callbacks change to each other would never end. After `state_machine_max_changes` changes in one call, 100 by default, an exception is thrown. Calling `update()` in a callback of the same machine throws one too.

If a callback throws an exception, changes that it requested before are forgotten, and the machine can still be used.
