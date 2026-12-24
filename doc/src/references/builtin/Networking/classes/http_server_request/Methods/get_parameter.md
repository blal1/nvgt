# get_parameter
Get a decoded parameter from the query of the URL or from a submitted form.

`string http_server_request::get_parameter(const string&in name, const string&in default_value = "") const;`

## Arguments:
* const string&in name: the name of the parameter.
* const string&in default_value = "": what to return if there is no such parameter.

## Returns:
string: the first value with that name, or default_value.

## Remarks:
Parameters of the URL come before those of a form. Forms are read if their type is `application/x-www-form-urlencoded`, which is what http::post() and url_post() send by default. Files uploaded with `multipart/form-data` are only available in body.
