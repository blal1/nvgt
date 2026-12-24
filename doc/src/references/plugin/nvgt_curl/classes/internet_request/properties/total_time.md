# total_time
The total time the request took to complete, in seconds.

`const double internet_request::total_time;`

## Remarks:
This property contains the total time from the start of the request until it completed, including connection time, data transfer, and any redirects. The value is in seconds and is populated after the request completes.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request@ req = internet_request("https://httpbin.org/delay/2");
	while (!req.complete) wait(5);
	alert("Time", "Request took " + round(req.total_time, 2) + " seconds");
}
```
