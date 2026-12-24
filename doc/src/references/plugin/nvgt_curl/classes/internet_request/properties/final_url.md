# final_url
The final URL after following any redirects.

`const string internet_request::final_url;`

## Remarks:
If the request was redirected (and `follow_redirects` is true), this property contains the URL that the request ultimately arrived at. If there were no redirects, this will be the same as the original `url`. This property is populated after the request completes.
