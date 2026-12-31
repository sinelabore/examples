# The design of the server

This text is for you if you want to read or change the models or the code. To use the server, the
[README](README.md) is enough. The numbers of parts, such as "part 4, 5.6.2", refer to the OPC UA
specification.

The model file `model/opcua_server.xml` has three classes, each with a state machine and its activities: `opcua`,
`session` and `subscription`.

## Which part does what

| Part | Where |
| --- | --- |
| Hello, channel, token lifetime, timeouts | state machine of the class `opcua` |
| Is a message complete, and which event is it | activity `nextMessage` |
| Check Hello, OpenSecureChannel, a message, token, sequence number | activities `check...` |
| Which service, and is it a reply or a fault | activity `handleService` |
| One service each | activities `getEndpoints`, `createSession`, `activateSession`, `closeSession`, `browse`, `browseNext`, `readValues`, `writeValues`, `findServers`, `registerNodes`, `unregisterNodes`, `translatePaths` |
| One node of a Browse, one value of a Read or a Write | activities `checkQuery`, `putReferences`, `takePoint`, `readNode`, `writeNode` |
| One path, one step of it | activities `translatePath`, `takeStep` |
| The device | `src/device/device.c` |
| The users and their rights | `src/device/userhandling.c`; asked by the activities `activateSession` and `writeNode` |
| How many wrong passwords | `src/server/sessions.c` |
| Decrypt a password | `src/security/password.c`; its format in `src/server/coding.c` |
| May a channel be opened, and is its first message right | activity `unlockOpen`, called by `checkOpen` |
| Keys of a channel, padding, signatures | `src/security/security.c`; called by the activities `checkMessage`, `grantToken`, `finishReply` |
| Which clients are let in | `src/device/clienthandling.c`; the folders `trusted` and `rejected` in `src/security/trust.c` |
| RSA, AES and SHA | `src/security/crypto.c`, with Mbed TLS |
| The security log | `src/device/securitylog.c`; called by the same activities and at the end of a session |
| The address space: find a node, derive its references, check the table | `src/server/nodes.c` |
| The standard nodes | `generated/standard_nodes.c`, taken from the node set of the OPC Foundation; their values in `src/server/server.c` |
| Nodes and values as Browse and Read send them | `src/server/attributes.c` |
| Values as Write brings them: type, range, storing | `src/server/writing.c` |
| May this request use the session, and when does the session end | state machine of the class `session`, asked by the activity `askSession` |
| The sessions, their tokens and who makes room | `src/server/sessions.c` |
| When a subscription sends values, a keep-alive or nothing, and when it is over | state machine of the class `subscription` |
| One cycle, one round of samples, one message with values | activities `startCycle`, `sampleItems`, `sendValues` |
| One service each | activities `createSubscription`, `modifySubscription`, `setPublishingMode`, `publish`, `republish`, `deleteSubscriptions`, `createItems`, `modifyItems`, `setMonitoringMode`, `deleteItems` |
| Which subscription gets the next Publish request | activity `servePublish` of the class `session`; the order in `src/server/subscriptions.c` |
| The Publish requests that wait | `src/server/publishing.c` |
| The monitored items, their samples and queues | `src/server/monitoring.c` |
| The certificate and the application URI in it | `src/security/certificate.c`; made by `src/security/identity.c` with Mbed TLS |
| Issue a token, keep the old one until the new one is used | activity `grantToken` |
| Binary encoding; numbers of the specification | `src/server/coding.c`; `src/server/ids.h` |
| Which client has to make room for another | `displaceable()` in `src/server/main.c`; the event `evDisplaced` of the class `opcua` |
| The main loop, up to 4 clients | `src/server/main.c` |
| Sockets, clocks, files, random numbers | `src/platform`: one file for macOS and Linux, one for Windows |

A check ends with a verdict: Accepted, Faulted (a ServiceFault; an open channel stays open),
Refused (an Error message, then the connection is closed) or Ignored.

## Decisions

### Connections

- One chunk of at most 8192 bytes in each direction; more is refused with BadRequestTooLarge.
- A token lives 1 s to 1 h, the channel a quarter longer than its last token.
- 10 s to send Hello, 10 s more to open the channel. The specification allows two minutes at most
  for Hello and wants the time to be configurable; here it is fixed in the model.
- Disconnected closes the socket on entry, not Connected on exit: the exit action would run before
  the transition's action, and the error message would never leave.
- A channel without a session has to make room when a new client finds all places taken, the oldest one
  first (part 4, 5.6.2). A channel that is still being opened counts as well. There is no time limit
  for a quiet one: the specification does not ask for it.
- A reply gets its sequence number when it is sent, not when it is begun: one that is given up for
  a fault must not leave a gap.

### Sessions

- A session is a machine of its own, not a state of the connection: it outlives a broken
  connection, and ActivateSession takes it to a new channel. A renewed channel does not touch it.
- `askSession` presets the result BadSecureChannelIdInvalid, and only a transition that accepts the
  event changes it. So the model of the session shows completely who may do what.
- Three sessions for four connections: the specification wants one channel more than sessions. A
  fourth CreateSession gives up the oldest session that was never activated; if there is none, it
  is refused with BadTooManySessions.
- A session ends after 1 s to 10 min without a request, as the client wishes. Sessions of clients
  that are gone keep their places so long.
- The authentication token is a random number of 32 bits. Without encryption it travels in
  clear text, which is one more reason to use it in a network.

### Nodes and values

- The nodes of the device are in namespace 2, with a URI of its own. Namespace 1 is the server's.
- A reply is one chunk, so a long Browse goes on with BrowseNext. The place where to go on belongs
  to the session, which keeps one; a new Browse takes it over. That is the least the
  specification allows.
- At most 32 nodes in a Browse, 100 values in a Read or a Write; clients find these limits in the
  ServerCapabilities. An array is read as a whole.
- A Write is read through to its end before the first value changes, so a damaged message changes
  nothing. After that every value stands for itself, as the specification wants it: one refused
  does not hold back the others.
- The time a client names for a value is kept and returned by Read; without one it is the time of
  the Write. If the device changes such a variable itself, the time stays that of the last Write.
  A status or a server time cannot be written: BadWriteNotSupported.
- RegisterNodes gives the NodeIds back as they are: there is no faster way to a node here.
- A path may lead to 16 nodes; more is BadTooManyMatches.
- The standard nodes are the 116 a small server needs, not the whole node set. The types have no
  members, so a client cannot learn from them what an instance of ServerType looks like.
- A unit and a range are nodes of their own below the variable, EngineeringUnits and EURange. The server
  makes them from the table when it starts, 64 at most (`ADDED_MAX` in `nodes.c`). Their ids are that of
  the variable plus 1000000000 or 2000000000, so your ids must be below 1000000000. The type of the
  variable follows from what it has: AnalogUnitType, AnalogItemType or AnalogUnitRangeType.
- Finding a node goes through the table from the start. That is fast enough for some hundred nodes.

### Subscriptions

- A Publish request is not answered at once. It waits in the session, at most 10 of them; the
  answer leaves from the timer of a subscription, or when the next request comes. The oldest one is
  refused with BadTooManyPublishRequests when there are more.
- The timer of a cycle is a named timer: it runs on when the state changes. It is set to the time
  left until the cycle is due, so a late cycle does not delay the next ones.
- Samples are taken by the main loop, not by the cycle: an item has a rate of its own. After a
  cycle with too much for one message, the waiting requests are used up at once.
- Sent messages are not kept: Republish finds none, and an acknowledgement is answered with
  GoodRetransmissionQueueNotSupported. Micro allows it: the queue is a conformance unit of its own,
  Subscription Retransmission Queue, which this profile does not include. The
  service Republish itself is required, and is there.
- A subscription ends with its session, also when CloseSession asks to keep it: without
  TransferSubscriptions no other session could take it over. After a broken connection
  ActivateSession brings the session back, and values queued meanwhile are sent.
- A subscription nobody asks for ends after its lifetime. It keeps one last message, BadTimeout,
  for the next Publish request, unless its place is needed.
- 2 subscriptions per session, 100 monitored items and 300 queued samples in all, 10 for one item;
  cycles of 100 ms to 60 s, samples every 100 ms at the fastest. One client can use up all items.
- A sample holds 256 bytes. A longer value is reported as BadEncodingLimitsExceeded; Read still
  gives it.
- The filter may name the trigger: status, value or time. There is no deadband.

### Security

- The certificate is in GetEndpoints, and in CreateSession once, not again in its endpoints. Clients
  with a receive buffer below about 2 KB get BadResponseTooLarge.
- Whatever is wrong with an encrypted password, the answer is BadIdentityTokenInvalid, as part 4 wants
  it, and it counts as a wrong attempt. The log does not say more either, only the trace does.
- On an encrypted channel a wrong message ends the connection, always with BadSecurityChecksFailed: the
  answer does not tell what was wrong with it.
- After a renewal the server goes on with the old keys until the client uses the new ones.
- The library has room for 32 keys, two for each client. A channel gives them back in the entry action of
  Disconnected, which no connection can leave out.
- A password longer than 64 bytes would need another format, RsaEncryptedSecret; it is not there.

**Encryption.** The policy is Basic256Sha256, which nearly every client supports, with the mode SignAndEncrypt.
The mode Sign and newer policies such as Aes256_Sha256_RsaPss are not there. The folder `trusted` holds exact
copies of certificates; there are no certificate authorities and no revocation lists. A client needs an RSA key of
2048 to 4096 bits. The cryptography is that of Mbed TLS, which only `src/security/identity.c` and
`src/security/crypto.c` use.

**The certificate of the server** is signed by itself, RSA 2048 with SHA-256, with the fields of part 6, 6.2.2. The
server takes its application URI, `urn:<host>:<APPLICATION_ID>`, from the certificate, so the two are always the
same. A certificate from elsewhere can be put in its place, in DER, with exactly one URI and below 3000 bytes.

**Time.** The time of day comes from the operating system; the profile calls this "OS based support". Lifetimes,
timeouts and cycles use a clock that is never set, so they stay right when somebody sets the time of day.

## Not done

- A client can name the largest response it accepts in CreateSession. The server reads this number but does not
  use it. It does respect the size agreed in Hello.
