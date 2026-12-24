# Access control
Manage the users of the server and what each of them may do. This needs Redis 6 or later.

1. `string redis_client::acl_whoami();`
2. `string[]@ redis_client::acl_list();`
3. `string[]@ redis_client::acl_getuser(const string&in username);`
4. `bool redis_client::acl_setuser(const string&in username, const string&in rules);`
5. `bool redis_client::acl_deluser(const string&in username);`

## Arguments:
* const string&in username (3, 4, 5): the name of the user.
* const string&in rules (4): a single rule, such as `on`, `+get` or `~player:*`.

## Returns:
* acl_whoami: the name of the user that this connection is logged in as.
* acl_list: a line for each user with their rules.
* acl_getuser: the names of the properties of the user and their values, one after the other. A property with several values is a single element with commas between them.
* acl_setuser: true if successful.
* acl_deluser: true if the user was deleted, false if there was no such user or the command failed.

## Remarks:
acl_setuser() creates the user if it doesn't exist. The rules argument is sent as one argument, so it can only contain one rule. Call the method once for each rule, or use execute() with ACL, SETUSER, the name and then all the rules, as in the example. A new user can't do anything until rules allow it.

Give each program a user that can only do what the program needs. This limits the damage if its password becomes known.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	// A user that can only read and write keys that begin with score.
	string password = file_get_contents("score_password.txt").trim_whitespace();
	if (password.empty()) {
		println("Put a password into score_password.txt first.");
		return;
	}
	string[] command = {"ACL", "SETUSER", "score_writer", "on", ">" + password, "~score:*", "+get", "+set"};
	redis_value@ result = r.execute(command);
	if (result is null) println("Failed: " + r.last_error);
	else println(result.get_string()); // OK, or the error message.
	println("Logged in as " + r.acl_whoami());
	string[]@ users = r.acl_list();
	for (uint i = 0; i < users.length(); i++) println(users[i]);
	r.disconnect();
}
```
