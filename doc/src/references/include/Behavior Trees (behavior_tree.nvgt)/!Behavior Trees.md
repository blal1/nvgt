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

## Nodes that do something
* `behavior_action(behavior_action_callback@ callback, behavior_action_callback@ cancel_callback = null)`: calls `behavior_status callback(dictionary@ data)`. If the action is interrupted while it is running, `cancel_callback` is called, whose result is ignored.
* `behavior_condition(behavior_condition_callback@ callback)`: calls `bool callback(dictionary@ data)` and succeeds if it returns true.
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
Derive a class from `behavior_node` and override `protected behavior_status on_update(dictionary@ data)`. `on_start` is called before the first update of each run, and `on_cancel` when a running node is interrupted. All three receive the dictionary of the tree.

Every node has the read-only property `bool is_running`, which is true between updates while the node wants to be continued, and the nodes with several children have `uint size`, the number of children. You can call `update(dictionary@ data)` and `cancel(dictionary@ data)` of a node yourself, for example from the `on_update` and `on_cancel` of a node that contains others.
