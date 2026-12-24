# mp_timestamp
A timestamp representing seconds and nanoseconds since the unix epoch (1970-01-01T0:00+0:00) stored as the standard msgpack extension type -1, the constant **MP_EXT_TIMESTAMP**.

Warning: Due to the fact that NVGT's timestamp precision is microseconds, round-tripping through NVGT timestamp objects is not lossless! The nanoseconds will be truncated to 0 and you will be left with microsecond precision.

## Constructors

| Signature | Purpose |
| --- | --- |
| `mp_timestamp(mp_ext &in);` | Construct an **mp_timestamp** object from an ext object of the correct type and format. If the ext object is not a timestamp, the type mismatch exception will be thrown, and if its payload has the wrong length or too many nanoseconds, an exception beginning with "msgpack invalid timestamp" will be. This constructor is used for explicit conversions. |
| `mp_timestamp(int64 seconds, uint nanoseconds);` | Construct an **mp_timestamp** object holding the specified timestamp, expressed in seconds since the epoch and nanoseconds since that second. Throws an exception beginning with "msgpack invalid timestamp" if nanoseconds is greater than 999999999. |
| `mp_timestamp(int64 microseconds);` | Construct an **mp_timestamp** object from the provided number of microseconds, which like the NVGT timestamp expresses the number of microseconds since the Unix epoch. |
| `mp_timestamp(timestamp&);` | Construct an **mp_timestamp** object based on the provided NVGT timestamp object. |

## Methods
### as_microseconds
Expresses the time of this timestamp in microseconds since the epoch, compatible with NVGT's timestamp convention.
```nvgt
const int64 as_microseconds();
```

## Properties
### seconds
The number of seconds since the epoch this timestamp represents, excluding leap seconds.
```nvgt
const int64 seconds;
```

### nanoseconds
The number of nanoseconds remaining after the above number of seconds.
```nvgt
const uint nanoseconds;
```

## Supported Operations
Mp_timestamp objects support equality comparison (`==`) with **mp_ext** objects, and will return not equal if either the time stamps do not match or if the other ext object is not a timestamp. They support relational comparison (`==, !=, <, <=, >, >=`) with **mp_timestamp** and NVGT **timestamp** objects. In the case of comparing with NVGT **timestamp** objects, comparison is made with full nanosecond precision, rather than throwing away nanoseconds to compare at the microsecond level. Thus these objects will not compare equal unless the nanoseconds portion of this timestamp object only stores down to microsecond precision, and has the actual nanoseconds part at 0.

Mp_timestamp objects support explicit conversion to timestamp in the form `timestamp(obj)`, and both implicit and explicit casts and conversion to ext objects.
