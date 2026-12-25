# Behavior Trees (behavior_tree.nvgt)
This include describes the decisions of an enemy or another character as a tree of small parts. Conditions ask something, actions do something, and other nodes combine them, for example "if the player is near, attack, otherwise patrol". Compared with a long function full of if statements, parts can be reused and rearranged, and an action can take many updates without blocking the game.

For a character with few clearly separated states, `state_machine.nvgt` is simpler.

## Example
```NVGT
#include "behavior_tree.nvgt"

int distance = 6, health = 3;

bool is_hurt(dictionary@ data) { return health < 2; }
bool is_near(dictionary@ data) { return distance <= 1; }
behavior_status flee(dictionary@ data) {
	println("The goblin runs away.");
	return BEHAVIOR_SUCCESS;
}
behavior_status attack(dictionary@ data) {
	println("The goblin attacks, and you hit back.");
	health--;
	return BEHAVIOR_SUCCESS;
}
behavior_status approach(dictionary@ data) {
	distance--;
	println("The goblin is " + distance + " steps away.");
	return distance > 1 ? BEHAVIOR_RUNNING : BEHAVIOR_SUCCESS;
}

void main() {
	behavior_tree goblin(behavior_selector(true)
		.add(behavior_sequence().condition(is_hurt).action(flee))
		.add(behavior_sequence().condition(is_near).action(attack))
		.action(approach));
	for (int i = 0; i < 8; i++) {
		goblin.update();
		wait(100);
	}
}
```

## behavior_status
Each node returns one of these from an update:

* `BEHAVIOR_SUCCESS`: it is done.
* `BEHAVIOR_FAILURE`: it could not be done, or a condition isn't met.
* `BEHAVIOR_RUNNING`: it needs more time and wants to be continued in the next update.

## behavior_tree
`behavior_tree(behavior_node@ root);`

* `behavior_status update();` Call this regularly. Several times per second is often enough for a character.
* `void cancel();` Interrupts what is running, for example because the character died.
* `behavior_node@ root`: the topmost node.
* `dictionary data`: is passed to every callback. Use it for what the character knows, so that many characters can share the same functions.

A node remembers what it is doing. Create new nodes for each character rather than using the same ones in several trees.

## Callbacks
* `funcdef behavior_status behavior_action_callback(dictionary@ data);` does something and returns how it went.
* `funcdef bool behavior_condition_callback(dictionary@ data);` returns whether a condition is met.

Both receive the `data` of the tree. Methods of an object can be used as well, for example `behavior_action_callback(this.attack)`.

## Nodes that do something
* `behavior_action(behavior_action_callback@ callback, behavior_action_callback@ cancel_callback = null)`: calls a function and returns its result. If the action is interrupted while it is running, `cancel_callback` is called, whose result is ignored.
* `behavior_condition(behavior_condition_callback@ callback)`: calls a function, and succeeds if it returns true and fails otherwise.
* `behavior_wait(uint64 minimum, uint64 maximum = 0)`: runs for a number of milliseconds, a random one if a maximum is given, and succeeds.

## Nodes with several children
* `behavior_sequence(bool reactive = false)`: runs its children one after the other. It fails as soon as one fails, and succeeds when all have succeeded.
* `behavior_selector(bool reactive = false)`: tries its children one after the other until one succeeds. It fails if all have failed.
* `behavior_random_selector()`: the same in random order.
* `behavior_parallel(bool any = false)`: runs its children at the same time. It fails as soon as one fails, and succeeds when all have succeeded, or already when one has if `any` is true. Children that are still running are then interrupted.

If a child is running, a sequence or selector continues with it in the next update. If it is reactive, it begins with the first child each time instead, so that something more important can interrupt the running one.

They have these methods, which return the node itself so that calls can be chained:

* `behavior_composite@ add(behavior_node@ node);` Adds any node.
* `behavior_composite@ action(behavior_action_callback@ callback, behavior_action_callback@ cancel_callback = null);`
* `behavior_composite@ condition(behavior_condition_callback@ callback);`

## Nodes with one child
* `behavior_inverter(behavior_node@ child)`: swaps success and failure.
* `behavior_optional(behavior_node@ child)`: succeeds even if the child fails.
* `behavior_repeat(behavior_node@ child, int times = -1)`: runs the child several times, at most once per update, or without end if times is negative. It fails if the child does.
* `behavior_cooldown(behavior_node@ child, uint64 duration)`: after the child has succeeded, fails for a number of milliseconds without running it.

## Your own nodes
Derive a class from one of the abstract classes below and override its `on_update`:

* `protected behavior_status on_update(dictionary@ data)`: does the work of one update.
* `protected void on_start(dictionary@ data)`: is called before the first update of each run.
* `protected void on_cancel(dictionary@ data)`: is called when a running node is interrupted.

All three receive the dictionary of the tree. These are the classes to choose from:

* `behavior_node`: for a node without children.
* `behavior_decorator`: for a node with one child. Store it in the protected handle `child` in your constructor, and call `update_child(data)` in `on_update`. It returns the status of the child, or `BEHAVIOR_FAILURE` if there is none. The child is cancelled together with your node.
* `behavior_composite`: for a node with several children, which are in the protected array `children`. It provides `add`, `action`, `condition` and `size`, and cancels every running child together with your node.
* `behavior_list`: the base of `behavior_sequence` and `behavior_selector`. It runs its children in order as long as they return the status in the protected property `go_on`, and also returns that status after the last one. Set `go_on` and the protected property `bool reactive` in your constructor. There is no need to override `on_update`.

If you override `on_cancel` in a class with children, call the method of the base class as well, for example `behavior_decorator::on_cancel(data);`, or the children are not interrupted.

Every node has the read-only property `bool is_running`, which is true between updates while the node wants to be continued, and the nodes with several children have `uint size`, the number of children. You can call `update(dictionary@ data)` and `cancel(dictionary@ data)` of a node yourself, for example from the `on_update` and `on_cancel` of a node that contains others.

This node gives up if its child takes too long:

```NVGT
#include "behavior_tree.nvgt"

class time_limit : behavior_decorator {
	private uint64 limit;
	private timer clock;
	time_limit(behavior_node@ child, uint64 limit) {
		@this.child = child;
		this.limit = limit;
	}
	protected void on_start(dictionary@ data) override { clock.restart(); }
	protected behavior_status on_update(dictionary@ data) override {
		if (clock.elapsed < limit) return update_child(data);
		on_cancel(data); // Interrupts the child.
		return BEHAVIOR_FAILURE;
	}
}

behavior_status search(dictionary@ data) { return BEHAVIOR_RUNNING; } // Never finds anything.
behavior_status give_up(dictionary@ data) {
	println("The guard gives up.");
	return BEHAVIOR_SUCCESS;
}

void main() {
	behavior_tree guard(behavior_selector()
		.add(time_limit(behavior_action(search), 500))
		.action(give_up));
	while (guard.update() == BEHAVIOR_RUNNING) wait(50);
}
```
