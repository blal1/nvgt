# git_repository_commit
Represents a commit in a Git repository.

## Remarks:
Commit objects are obtained from git_repository::commit(), git_repository::commit_lookup(), or git_repository_commit_iterator. They provide access to commit metadata like the message, author, timestamp, and parent commits.

## Example:
```nvgt
git_repository_commit@ c = repo.commit_lookup("abc123def456...");
println("Commit: " + c.id);
println("Author: " + c.author + " <" + c.author_email + ">");
println("Time: " + c.time);
println("Subject: " + c.summary);
println("Body: " + c.body);
```
