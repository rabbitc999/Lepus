# Chapter 27 Student Information Management System

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../27-学生信息管理系统.md)
<!-- END LANGUAGE NAVIGATION -->

> This release removes some standard-library modules and the big-number/reflection features used by this chapter. Treat the examples as design reference and adapt them to the kept modules in [the standard library overview](../../en/07-stdlib-overview.md) before running them on the current compiler.


The log tool reads complete input before producing output. Network input may arrive in fragments while other clients are waiting. Follow one request first, then interleave several connections.

The real project is [example/http-files](../../../example/http-files/). It binds 127.0.0.1 and serves three explicit text routes. This teaching subset supports GET, HEAD and connection-close responses. It does not implement TLS, request bodies, persistence, ranges or binary file service.

## 27.1 Run and Observe

From the repository root:

```sh
lepus run example/http-files/src/main.lep -- 8080 example/http-files/public
```

Arguments after -- specify port and resource directory. All three files load before listening. Windows paths must use characters supported by the current file-opening path; text content is UTF-8. Browse http://127.0.0.1:8080/notes.txt or use curl -i, then request /missing and inspect 404. Interrupt the server from its terminal.

## 27.2 Delimit a Response

The wire uses CRLF at header line boundaries:

```text
HTTP/1.1 200 OK
Content-Type: text/plain; charset=utf-8
Content-Length: 6
Connection: close

hello
```

The body here is hello followed by a newline: six UTF-8 bytes. The status line identifies the result, headers describe the representation and length, and a blank line starts the body.

```lepus
fn response(int64 status, String contentType, String body, bool headOnly) -> String {
    let mut result : String = "HTTP/1.1 " + format("{}", status) + " " + reason(status) + "\r\n";
    result += "Content-Type: " + contentType + "\r\n";
    result += "Content-Length: " + format("{}", body.length()) + "\r\n";
    result += "Connection: close\r\nX-Content-Type-Options: nosniff\r\n";
    if (status == 405)
    {
        result += "Allow: GET, HEAD\r\n";
    }
    result += "\r\n";
    if (!headOnly)
    {
        result += body;
    }
    return result;
}
```

The first section builds status and headers. body.length() counts UTF-8 bytes, including for Chinese text. A 405 response adds Allow. The final headOnly branch omits the body for HEAD while retaining the complete representation length. Connection: close matches the implementation's lifecycle.

## 27.3 Prepare Fixed Resources at Startup

Asset stores route, contentType and body as strings. Loading before listening removes file access from request handling.

```lepus
fn loadAssets(String root) -> Result<List<Asset>, Error> {
    let mut assets : List<Asset>;
    assets.push(loadAsset(root, "/", "index.html", "text/html; charset=utf-8")?);
    assets.push(loadAsset(root, "/notes.txt", "notes.txt", "text/plain; charset=utf-8")?);
    assets.push(loadAsset(root, "/style.css", "style.css", "text/css; charset=utf-8")?);
    return Ok(assets);
}
```

The list receives three assets. Each ? propagates loading failure, and only complete success reaches Ok. loadAsset owns a local FileStream, enforces a 1 MiB limit and releases the file at scope exit. Network targets are never concatenated into disk paths; traversal-shaped targets do not match the fixed table.

## 27.4 Read the Parser in Four Sections

Request stores errorStatus, method and route. parseRequest starts with 400 and validates before reporting success:

1. Reject invalid control bytes and split CRLF lines. The request line must have three components.
2. Accept HTTP/1.0 or HTTP/1.1, require an origin-form target and reject fragments. HTTP/1.1 requires one nonempty Host.
3. Check conservative field names. Reject folded fields, Transfer-Encoding and nonzero Content-Length; this server does not parse bodies.
4. Accept GET or HEAD, strip the query for routing, use 405 for other methods and 505 for unsupported versions.

Read the full implementation in [http_files.lep](../../../example/http-files/src/http_files.lep). Trace a valid request, then remove Host and find the early return. This is the stated subset, not a complete HTTP implementation. Consult [RFC 9112](https://www.rfc-editor.org/rfc/rfc9112.html) for protocol syntax.

## 27.5 Select a Route

```lepus
fn reply(String head, List<Asset> &const assets) -> String {
    let mut request : Request = parseRequest(head);
    let mut headOnly : bool = request.method == "HEAD";
    if (request.errorStatus != 0)
    {
        return response(request.errorStatus, "text/plain; charset=utf-8", reason(request.errorStatus) + "\n", headOnly);
    }
    for (Asset asset in *assets)
    {
        if (asset.route == request.route)
        {
            return response(200, asset.contentType, asset.body, headOnly);
        }
    }
    return response(404, "text/plain; charset=utf-8", "Not Found\n", headOnly);
}
```

The first section returns parse errors before route lookup. The second determines HEAD behavior and compares routes against preloaded assets. A match produces 200; otherwise 404. It never attempts an arbitrary filename on disk. Request validity and resource existence are separate checks.

## 27.6 Connection State

Connection owns a socket, Reading or Writing phase, input and output buffers, a sent offset and a deadline. A closed socket marks an available slot.

Reading accumulates fragments until CRLF CRLF. Writing retains unsent bytes across partial writes. Headers are capped at 8192 bytes. Each phase has a total two-second deadline, without indefinite extension for trickled input.

## 27.7 Advance One Step

```lepus
fn advance(Connection &mut connection, List<Asset> &const assets) {
    if (connection.phase == Phase::Reading)
    {
        let mut part : String = connection.socket.receiveAsync((int32)1024);
        if (!part.isEmpty())
        {
            let mut searchFrom : int64 = connection.input.length() - 3;
            if (searchFrom < 0) { searchFrom = 0; }
            connection.input += part;
            if (connection.input.length() > 8192)
            {
                startReply(connection, response(431, "text/plain", "Header too large\n", false));
                return;
            }
            let mut end : int64 = connection.input.indexOf("\r\n\r\n", searchFrom);
            if (end >= 0)
            {
                startReply(connection, reply(connection.input.substring(0, end + 4), assets));
                return;
            }
        }
        else if (connection.socket.status() != std::net::NET_PENDING)
        {
            connection.socket.close();
            return;
        }
        if (nowMs() >= connection.deadline)
        {
            startReply(connection, response(408, "text/plain", "Request timed out\n", false));
        }
        return;
    }
    let mut count : int64 = connection.socket.sendAsync(connection.output, connection.sent);
    if (count > 0)
    {
        connection.sent += count;
    }
    if (connection.sent >= connection.output.length() || count < 0 || nowMs() >= connection.deadline)
    {
        connection.socket.close();
        connection.input = "";
        connection.output = "";
    }
}
```

Reading appends a nonempty fragment, checks the cap and looks for a complete header. It prepares either 431 or a parsed response, without waiting for transmission to finish. An empty receive requires a status check: NET_PENDING means no data yet, while other states close the connection. A deadline prepares 408.

The header search uses String.indexOf beginning three bytes before the new fragment. This detects a delimiter split across reads without repeatedly converting and scanning the complete prefix.

Writing calls sendAsync and increments sent only for a positive count. Completion, error or deadline closes the socket and clears buffers. Retaining the offset is essential to avoiding repeated prefixes.

## 27.8 Interleave Eight Connections

Read serve in three sections:

1. Accept one peer without blocking. Move it into an empty slot and initialize state. Close excess peers rather than building an unbounded queue.
2. Visit all live slots and advance each once. A slow client's incomplete input does not block other slots.
3. Check the optional total accepted-connection limit, count active sockets and sleep briefly between rounds.

The eight-slot capacity differs from acceptLimit, which is a process-wide stopping condition. Zero means ongoing service. Socket ownership remains in one context. Interleaved waits do not parallelize CPU work across cores.

## 27.9 Verify Through Real Requests

[tests/lepus_book_projects.py](../../../tests/lepus_book_projects.py) exports once and tests real TCP responses, HEAD, UTF-8 length, queries, missing routes, unsupported methods, malformed requests and timeouts.

A fragmented-request case leaves one header incomplete while another client retrieves a file, then completes the first header. This directly checks nonblocking progression. Tests use port 0 and a bounded server that exits after its configured requests, avoiding fixed-port assumptions.

### Check path dispatch first

Verify status dispatch with two fixed paths before starting a server.

<!-- verify-book -->
```lepus
fn status(String route) -> int64 {
    if (route == "/health") {
        return 200;
    }
    return 404;
}
fn main() {
    println("{} {}", status("/health"), status("/missing"));
}
```

```text
200 404
```

The first half turns a request into a response over the network. When that response must carry login, permissions and school data, the request passes through further checks. Follow the same request onward to the database and back to the page.

Bring types, borrows, errors and modules into one request: authenticate a user, determine access scope, read or change school data and display the outcome. Correct behavior also requires valid relations, explainable failures, successful startup and enforced authorization.

This chapter follows the repository's real student system: login, permissions, students, classes, grades, subjects and teachers. Administrator, teacher and student roles connect configuration, authentication, data relations, UI and delivery. Screenshots and historical acceptance describe their actual environment rather than universal platform validation.

## 27.10 Start with actions and data boundaries

Start with one observable action: a teacher signs in and corrects a grade for a class they teach. The application must identify the account, class/subject assignment, student relation and valid score. The page initiates the action while the backend checks those relationships.

Administrators manage accounts, reference data and assignments; teachers work within assigned scope; students read their own records. Establish these rules before arranging pages and routes instead of retrofitting authorization after building buttons.

| Area | Main actions | Boundary |
| --- | --- | --- |
| Login | Sign in, sign out, change password | Business APIs require authentication |
| Permissions | Roles, enabled status, teaching assignments | Administrator writes only |
| Students | ID, name, age, class and account link | Administrator writes; teachers read assigned classes; students read self |
| Classes | Code and name | Administrator writes; others read related classes |
| Grades | Student, subject, teacher, term and score | Teachers write assigned scope; students read self |
| Subjects | Code and name | Administrator writes; others read related subjects |
| Teachers | Staff number, name and account link | Administrator writes; others read related teachers |

The browser displays appropriate actions, but the backend enforces the boundary even for manually constructed HTTP requests.

## 27.11 Trace a request through the modules

![Architecture: browser, authentication, data scopes and MySQL](../images/students-architecture-en.png)

The project lives in [example/students-server](../../../example/students-server/). main.lep connects the database and accepts TCP connections. httpd.lep reads bounded requests and returns HTML or JSON. school_api.lep dispatches routes; school_auth.lep verifies sessions; school_data.lep handles school records and teaching scope; school_accounts.lep handles accounts and passwords.

store.lep owns database connection configuration and api.lep provides responses and ID parsing. crypto.lep calls system C ABI for random bytes and password derivation. The frontend is web/index.html, with its styles and script served in the same page without an external CDN.

## 27.12 Configure and start the application

The verified environment is Windows x64, the external LLVM compiler, MySQL 8 and Edge. The authentication example binds C:/Windows/System32/bcrypt.dll directly. Adjust declarations for a different Windows installation; another operating system requires a corresponding authentication implementation. Changing a target triple alone does not establish application portability.

Copy config.example.json to an untracked local configuration and provide a database account permitted to use the test database. Keep real database passwords out of source control.

```json
{
  "host": "127.0.0.1",
  "user": "school_app",
  "password": "replace-with-local-secret",
  "database": "lepus_school",
  "port": 3306
}
```

Host and port identify the database server, serving a different purpose from the web listener's port 8787. User and password authenticate the application's MySQL connection; database selects its schema. These are not credentials for browser login to the student system.

The password is placeholder text for a local test configuration, not a secret to retain in the book or Git. JSON quotes delimit keys and string values, while port is numeric. Successful parsing only validates readable configuration; schema existence and account privileges still require a real connection.


Run from the repository root. The three application arguments are the port, web directory and database configuration:

```sh
lepus run example/students-server/src/main.lep -- 8787 example/students-server/web example/students-server/config.local.json
```

Lepus run compiles and executes the project entry. The double dash separates compiler options from application arguments. The following three values specify the web port, static-page directory and MySQL configuration file in that order. Reordering them changes their interpretation.

These paths assume the documented repository-root working directory. Copying the command after changing into src would alter resolution. Observe database connection and initialization before opening the browser. Compilation success alone does not establish listening, readable assets or working authentication. The database's 3306 port is not the web entry.


Open http://127.0.0.1:8787. An empty database gets school_-prefixed tables and a randomly generated admin password printed once to the console. Existing accounts are not reset. No demonstration records are inserted, and an existing students table is neither migrated nor deleted.

## 27.13 Login, sessions and password updates

![Actual application: login](../images/students-login.png)

Login verifies PBKDF2-HMAC-SHA256 with a random per-account salt and 600000 iterations. Session tokens come from system random bytes and remain in server process memory and current page memory, not localStorage. Refreshing the page or restarting the service requires login again.

Requests send a Bearer token in Authorization. Sessions last 30 minutes; every request rechecks account status and version. Disabling an account or changing its role or password invalidates old sessions. Five failed passwords lock an account for 15 minutes. Persistent lockout uses the database wall clock; process-local session expiry uses a monotonic clock.

The example listens on local HTTP. Cross-machine deployment needs HTTPS and operational work appropriate to concurrency, account recovery and auditing. Password recovery, distributed sessions and background tasks are not implemented. See [Windows CNG](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/) and [OWASP password storage](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).

## 27.14 Create reference data in dependency order

Create classes and subjects first, then accounts, teachers and students, and finally teaching assignments. An account role is distinct from a person’s name: a teacher user_id must link to a teacher account and a student link to a student account. Administrators may maintain person records without a login account.

![Actual application: administrator overview with two classes, two students and two grade records](../images/students-admin-overview.png)

Class codes, subject codes, student numbers, staff numbers and usernames are individually unique. Students reference classes; assignments reference teachers, classes and subjects; grades reference students, subjects and teachers. Foreign keys protect referenced records. Duplicate identifiers, invalid links and out-of-range grades return failures shown by the page.

## 27.15 Teaching assignments and grade writes

![Actual application: administrator assigns teacher, class and subject](../images/students-admin-permissions.png)

A teaching assignment combines teacher_id, class_id and subject_id. Grade writes verify an assignment for the student’s current class, selected subject and teacher, and verify that teacher belongs to the logged-in account. Knowing another grade ID does not grant access.

![Actual application: teacher updates an authorized mathematics grade](../images/students-teacher-grades.png)

Grades are unique by student, subject and term, with scores from 0 to 100. PUT treats unchanged data as a valid update of an existing record rather than inferring absence from MySQL affected=0. Authorization follows current assignments while existing grades remain. A student can still resolve teachers and subjects referenced by their historical grades.

## 27.16 Student read-only and narrow-screen views

![Actual application: a student sees only their own profile](../images/students-student-students.png)

Student views have no create, edit or delete actions, and the backend rejects those writes too. Overview counts describe data visible to the current account: a student count of one means one accessible profile, not the school population.

![Actual application: the student view at 390 pixels, with navigation and table scrolling inside their own regions](../images/students-student-mobile.png)

Views share navigation, headers, statistics, filtering and pagination. Narrow screens use horizontal navigation and internal table scrolling without page overflow. Dialogs support keyboard focus, Escape and cancellation, with duplicate submission prevented while saving.

## 27.17 Input, SQL and browser output

The backend accepts fixed table and column names; paths cannot become arbitrary SQL identifiers. JSON fields receive separate text, integer or score validation, followed by length, range and relationship checks. The current MySQL trait uses Database.quote for text literals; SQLite parameter binding does not imply the same MySQL API exists.

The browser assigns user data through textContent rather than interpreting names as innerHTML. Filtering and pagination operate on loaded records. List queries allow at most 10000 records and return an error beyond that; cursor pagination for larger datasets is not implemented.

| Route | Method | Meaning |
| --- | --- | --- |
| /api/auth/login | POST | Sign in |
| /api/auth/me | GET | Current account |
| /api/auth/logout | POST | Revoke current token |
| /api/auth/password | POST | Verify old password and replace it |
| /api/accounts | GET/POST | Administrator lists or creates accounts |
| /api/accounts/id | PUT/DELETE | Update or delete an account |
| /api/students and other entity routes | GET/POST | Scoped list or create |
| /api/students/id and other entity routes | PUT/DELETE | Check data scope before update or delete |

Other entity routes are classes, grades, subjects, teachers and assignments. Error responses consistently contain an error field.

## 27.18 Export and acceptance

A native export still needs the web directory, database configuration and MySQL client dependencies. Process-local sessions are not part of a database backup; verify account links and foreign keys when backing up business data. Chapter 26 covers deployment and cross-compilation boundaries.

Acceptance uses an isolated temporary database for valid CRUD, duplicate and foreign-key rejection, role isolation, unauthorized teacher writes, session revocation and browser interactions. It closes the service and drops only that test database afterward. The entry points are [students_server.py](../../../tests/students_server.py) and [students_server_ui.py](../../../tests/students_server_ui.py).

Screenshots come from the real Windows x64 service, an isolated MySQL database and Edge. Names, classes and scores are acceptance data, and the shown roles and counts reflect actual access results.

### Check record updates independently

Check a fixed student record before connecting storage.

<!-- verify-book -->
```lepus
struct Student {
    String name;
    int64 score;
}
fn main() {
    let mut student : Student;
    student.name = "Ada";
    student.score = 40;
    student.score += 2;
    println("{} {}", student.name, student.score);
}
```

```text
Ada 42
```

### Summary

Follow a teacher's grade correction end to end: the browser submits a token and data, the server validates session/account state, checks fields and teaching scope, writes the database and returns an outcome for the page. Testing only buttons or only writes does not cover that chain.

Structures organize values, enums and Result express states, modules separate responsibilities, C ABI connects system capabilities and native compilation defines delivery. Preserve these boundaries and add positive and negative acceptance cases when extending the application rather than generalizing local results to arbitrary deployment.

## 27.19 Follow a Request Through the Router

```lepus
fn handle(Database &mut database, State &mut state, Request &const request) -> Reply {
    if (request.path == "/api/auth/login")
    {
        if (request.method != "POST") { return errorReply(405, "登录需要 POST"); }
        return login(&database, &state, request.body);
    }
    let user = match (authenticate(&database, &state, &request)) {
        Value(value) => { value }
        None => { return errorReply(401, "请登录，会话已失效或账号已更新"); }
    };
    if (request.path == "/api/auth/me" && request.method == "GET") { return jsonReply(200, userJson(user)); }
    if (request.path == "/api/auth/logout" && request.method == "POST")
    {
        logout(&state, &request);
        return jsonReply(200, "{\"ok\":true}");
    }
    if (request.path == "/api/auth/password" && request.method == "POST") { return changePassword(&database, user, request.body); }
    if (!Text::startsWith(request.path, "/api/")) { return errorReply(404, "接口不存在"); }
    let mut entity : String = request.path[5:];
    let mut id : int64 = 0;
    let mut separator : int64 = Text::find(entity, "/");
    if (separator >= 0)
    {
        id = parseId(entity[(separator + 1):]);
        entity = entity[0:separator];
        if (id <= 0) { return errorReply(400, "记录编号无效"); }
    }
    if (entity == "accounts")
    {
        if (request.method == "GET" && id == 0) { return school_accounts::list(&database, user); }
        return school_accounts::write(&database, user, request.method, id, request.body);
    }
    if (request.method == "GET" && id == 0) { return school_data::list(&database, entity, user); }
    return school_data::write(&database, entity, user, request.method, id, request.body);
}
```

Read the function in four sections. Login is the only unauthenticated route and requires POST. Every other request passes authenticate; None returns 401 before routing, and user comes from server-side validation.

Next, handle identity, logout and password routes, then split the remaining API target into entity and optional id. Reject invalid identifiers. Finally dispatch account operations separately from school data. List and write functions receive the authenticated user and enforce role and teaching scope again. Authentication alone does not authorize arbitrary grade updates. Trace one teacher request through identity, id parsing and the school_data authorization check.

## 27.20 From a Connection to Business Logic

```lepus
fn serve(Database &mut database, State &mut state, TcpSocket &mut peer, String page) {
    let mut request : Request = match (readRequest(peer, 10000)) {
        Ok(value) => { value }
        Fail(_) => { return; }
    };
    if ((request.path == "/" || request.path == "/index.html") && request.method == "GET")
    {
        let sent = sendResponse(peer, 200, "OK", "text/html; charset=utf-8", page);
        if (sent.isErr()) { eprintln("发送首页失败：{}", sent.error().toString()); }
        return;
    }
    let mut reply : Reply = handle(&database, &state, &request);
    let mut reason : String = "OK";
    if (reply.status == 400) { reason = "Bad Request"; }
    elif (reply.status == 401) { reason = "Unauthorized"; }
    elif (reply.status == 403) { reason = "Forbidden"; }
    elif (reply.status == 429) { reason = "Too Many Requests"; }
    elif (reply.status == 503) { reason = "Service Unavailable"; }
    elif (reply.status == 404) { reason = "Not Found"; }
    elif (reply.status == 405) { reason = "Method Not Allowed"; }
    elif (reply.status == 500) { reason = "Internal Server Error"; }
    let sent = sendResponse(peer, reply.status, reason, reply.contentType, reply.body);
    if (sent.isErr()) { eprintln("发送响应失败：{}", sent.error().toString()); }
    eprintln("{} {} -> {}", request.method, request.path, reply.status);
}
```

The mutable references refer to the service's database, session state and current socket; page is preloaded HTML. The first section reads a request and handles the homepage without entering API routing. A failed read returns for outer resource cleanup, not as business success.

The second section invokes school_api::handle, maps Reply status to reason text and sends the common response. Logging records method, path and status, without passwords or full tokens. Trace GET /api/grades through these handoffs.

## 27.21 Login: Validate Input and Create a Session

```lepus
fn login(std::sql::Database &mut database, State &mut state, String body) -> api::Reply {
    prune(&state);
    let value = match (std::json::parse(body)) {
        Ok(json) => { json }
        Fail(_) => { return api::errorReply(400, "登录数据必须是 JSON 对象"); }
    };
    let mut username : String = stringField(&value, "username");
    let mut password : String = stringField(&value, "password");
    if (username.isEmpty() || len(username) > 64 || len(password) < 1 || len(password) > 1024)
    {
        return api::errorReply(400, "请填写有效账号与口令");
    }
    let rows = database.exec("SELECT id,username,role,version,enabled,salt,digest,failed_count,locked_until,CAST(UNIX_TIMESTAMP()*1000 AS SIGNED) AS now_ms FROM school_users WHERE username=" + database.quote(username));
    if (!rows.ok) { return api::errorReply(503, "账号服务暂不可用"); }
    if (rows.rowCount() != 1)
    {
        let ignored = crypto::derive(password, "school-unknown-account", (uint64)600000);
        return api::errorReply(401, "账号、口令无效或账号暂不可用");
    }
    let mut now : int64 = rows.intAt(0, 9);
    if (rows.intAt(0, 8) > now) { return api::errorReply(429, "登录尝试过多，请稍后再试"); }
    let mut digest : String = match (crypto::derive(password, rows.textAt(0, 5), (uint64)600000)) {
        Ok(value) => { value }
        Fail(_) => { return api::errorReply(503, "认证服务暂不可用"); }
    };
    let mut id : int64 = rows.intAt(0, 0);
    if (rows.intAt(0, 4) != 1 || !crypto::equalDigest(digest, rows.textAt(0, 6)))
    {
        let mut attempts : int64 = rows.intAt(0, 7) + 1;
        let mut until : int64 = 0;
        if (attempts >= 5) { until = now + 900000; attempts = 0; }
        let failed = database.exec("UPDATE school_users SET failed_count=" + attempts.toString() + ",locked_until=" + until.toString() + " WHERE id=" + id.toString());
        return api::errorReply(401, "账号、口令无效或账号暂不可用");
    }
    if (len(state.sessions) >= 4096) { return api::errorReply(503, "会话数量已达上限"); }
    let mut random : String = match (crypto::token()) {
        Ok(value) => { value }
        Fail(_) => { return api::errorReply(503, "无法创建会话"); }
    };
    let mut session : Session;
    session.token = random; session.userId = id; session.version = rows.intAt(0, 3); session.expires = nowMs() + 1800000;
    state.sessions.push(session);
    let reset = database.exec("UPDATE school_users SET failed_count=0,locked_until=0 WHERE id=" + id.toString());
    let mut user : User;
    user.id = id;
    user.username = rows.textAt(0, 1);
    user.role = rows.textAt(0, 2);
    user.version = session.version;
    return api::jsonReply(200,
        "{\"token\":" + quoteJson(session.token)
        + ",\"user\":" + userJson(user) + "}");
}
```

Read login in three sections. First prune expired sessions, parse JSON, read actual string fields and validate lengths. Next query by a quoted username, check lockout, derive the candidate digest with the stored salt and compare it. An unknown account still performs a derivation before returning the common invalid-credential response.

Only success creates a random token, retaining user id, account version and a monotonic expiry from the same nowMs() helper used for connection deadlines earlier. quoteJson escapes quotes, backslashes and control bytes before the token is concatenated into the JSON response. Sessions contain no password. The response exposes only token and public user data; it does not grant the browser control over roles.

Locate input errors (400), invalid credentials (401) and unavailable services (503). These imply different recovery actions. Database write results also matter; stricter deployment needs should tighten transaction boundaries around session establishment and failure-counter updates.

## 27.22 Return with a Token and Revalidate the Account

```lepus
fn authenticate(Database &mut database, State &mut state, Request &const request) -> Option<User> {
    prune(&state);
    let mut token : String = bearer(&request);
    if (token.isEmpty()) { return None; }
    for (Session session in state.sessions)
    {
        if (!equalDigest(session.token, token)) { continue; }
        let rows = database.exec("SELECT id,username,role,version FROM school_users WHERE enabled=1 AND id=" + session.userId.toString());
        if (!rows.ok || rows.rowCount() != 1 || rows.intAt(0, 3) != session.version) { return None; }
        let mut user : User;
        user.id = rows.intAt(0, 0);
        user.username = rows.textAt(0, 1);
        user.role = rows.textAt(0, 2);
        user.version = rows.intAt(0, 3);
        return Value(user);
    }
    return None;
}
```

First prune sessions and extract one Bearer token; malformed or empty input returns None. Next compare against server-side tokens, then query an enabled account and require the stored version to match. Disabling or updating an account invalidates an old session.

Finally construct User from id, username, role and version. Value(user) proves authentication, not authorization to modify a particular grade. This teaching trait also maps database lookup failures to None rather than exposing a distinct infrastructure error.

## 27.23 Why a Teacher Cannot Modify Any Grade

```lepus
fn relations(Database &mut database, String entity, JsonValue &const body, User user) -> bool {
    if (entity == "students" || entity == "teachers")
    {
        let mut account : int64 = integer(&body, "user_id");
        if (account > 0)
        {
            let mut role : String = "student";
            if (entity == "teachers") { role = "teacher"; }
            let rows = database.exec("SELECT id FROM school_users WHERE id=" + account.toString() + " AND role=" + database.quote(role));
            if (!rows.ok || rows.rowCount() != 1) { return false; }
        }
    }
    if (entity == "grades")
    {
        let mut sql : String = "SELECT a.id FROM school_assignments a JOIN school_students s ON s.class_id=a.class_id JOIN school_teachers t ON t.id=a.teacher_id WHERE s.id=" + integer(&body,"student_id").toString()
            + " AND a.subject_id=" + integer(&body,"subject_id").toString() + " AND a.teacher_id=" + integer(&body,"teacher_id").toString();
        if (user.role == "teacher") { sql += " AND t.user_id=" + user.id.toString(); }
        let rows = database.exec(sql);
        if (!rows.ok || rows.rowCount() != 1) { return false; }
    }
    return true;
}
```

The first section verifies that linked student and teacher records use accounts with the corresponding role. Matching names do not establish account ownership.

For grades, join the student's class, teaching assignment and teacher, requiring all submitted identifiers to agree. A teacher additionally needs t.user_id=user.id, preventing substitution of another teacher's id.

Only one successful result authorizes the target association. Updating an existing row also requires access to the original record; write checks that separately.

## 27.24 Validate Before Writing

```lepus
fn write(Database &mut database, String entity, User user, String method, int64 id, String text) -> Reply {
    let mut source : String = table(entity);
    if (source.isEmpty()) { return errorReply(404, "板块不存在"); }
    if (user.role != "admin" && !(user.role == "teacher" && entity == "grades")) { return errorReply(403, "没有此操作权限"); }
    if (method != "POST" && method != "PUT" && method != "DELETE") { return errorReply(405, "请求方法不支持"); }
    if ((method == "POST" && id != 0) || (method != "POST" && id <= 0)) { return errorReply(400, "记录编号无效"); }
    let mut condition : String = "id=" + id.toString() + " AND (" + rowFilter(entity,user) + ")";
    if (id > 0)
    {
        let existing = database.exec("SELECT id FROM " + source + " WHERE " + condition);
        if (!existing.ok) { return errorReply(503, "读取记录失败"); }
        if (existing.rowCount() != 1) { return errorReply(404, "记录不存在或无权访问"); }
    }
    let mut sql : String = "DELETE FROM " + source + " WHERE " + condition;
    if (method != "DELETE")
    {
        let body = match (parse(text)) {
            Ok(value) => { value }
            Fail(_) => { return errorReply(400, "记录必须是 JSON 对象"); }
        };
        if (!body.isObject()) { return errorReply(400, "记录必须是 JSON 对象"); }
        let mut names : List<String> = fields(entity);
        let mut columns : String = "";
        let mut values : String = "";
        let mut updates : String = "";
        for (String name in names)
        {
            let mut item : String = match (literal(&database, &body, name)) {
                Ok(value) => { value }
                Fail(error) => { return errorReply(400, error.toString()); }
            };
            if (!columns.isEmpty()) { columns += ","; values += ","; updates += ","; }
            columns += name; values += item; updates += name + "=" + item;
        }
        if (!relations(&database, entity, &body, user)) { return errorReply(403, "账号角色不匹配，或教师未获该班级与科目授权"); }
        sql = "INSERT INTO " + source + "(" + columns + ") VALUES (" + values + ")";
        if (method == "PUT") { sql = "UPDATE " + source + " SET " + updates + " WHERE " + condition; }
    }
    let result = database.exec(sql);
    if (!result.ok) { return errorReply(400, "保存失败：编号重复、关联不存在，或记录仍被其他数据使用"); }
    return jsonReply(200, "{\"ok\":true}");
}
```

The first section validates entity, role, method and identifier shape. Students cannot write; teachers write only grades. Existing rows must match both id and rowFilter, so knowing an identifier is insufficient.

The second parses JSON and iterates only server-approved column names. literal validates each value, quotes text and restricts scores to zero through one hundred. It builds columns, values and assignments in matching order.

The third checks relations and selects INSERT, UPDATE or DELETE. Only successful execution returns {"ok":true}. Uniqueness, foreign keys and referenced-record constraints remain database checks.

Read backward from exec and list every preceding identity, scope, field and association check. A teacher submitting a grade for an unauthorized class should fail here even when manually sending the HTTP request.

### Decode a JSON object into a checkable input value

Grade writes have fixed fields. This standalone example uses school_grades fields student_id, subject_id, teacher_id, term and score. It combines decoding and field validation in a function that can be tested independently.

<!-- verify-book -->
```lepus
import std::json;

struct GradeInput
{
    @std::json::Field("student_id") int64 student;
    @std::json::Field("subject_id") int64 subject;
    @std::json::Field("teacher_id") int64 teacher;
    String term;
    float64 score;
    $Json<GradeInput>(toJson, fromJson);
}

fn parseGrade(String text) -> Result<GradeInput, Error> {
    let mut input : GradeInput = GradeInput::fromJson(text)?;
    if (input.student <= 0 || input.subject <= 0 || input.teacher <= 0
        || input.term.isEmpty() || input.term.length() > 40
        || input.score < 0.0 || input.score > 100.0)
    {
        return MessageError::from("成绩字段无效");
    }
    return Ok(input);
}

fn demonstrateGrade() -> Result<bool, Error> {
    let mut text : String = "{\"student_id\":7,\"subject_id\":2,\"teacher_id\":3,\"term\":\"2026-1\",\"score\":92.5}";
    let mut input : GradeInput = parseGrade(text)?;
    println("{} {}", input.student, input.score);
    input.score = 101.0;
    assert(parseGrade(input.toJson()?).isErr());
    println("拒绝无效成绩");
    return Ok(true);
}
fn main() {
    match (demonstrateGrade()) {
        Ok(_) => {}
        Fail(error) => { println("{}", error.toString()); }
    }
}
```

```text
7 92.50000000
拒绝无效成绩
```

GradeInput describes the write fields. Three Field annotations map external underscore-separated keys to shorter member names; term and score keep their names. Json derivation handles object shape, field types and encoding. Missing required fields, unknown keys and unrepresentable numbers produce Error from fromJson.

The ? operator propagates decoding failures before a GradeInput is available. The if then checks positive identifiers, a nonempty term of at most 40 bytes and a score from 0 through 100. These are explicit business constraints: float64 alone does not mean a percentage grade. Validation failures use MessageError through the common Error trait.

main decodes valid input and prints the student identifier and score. It then changes the score to 101, encodes it and sends it through the same entry, verifying rejection. This exercises decoding, validation and encoding together.

Successful decoding still requires the role and record-scope checks in write, the teaching-association checks in relations and SQL literal conversion. An acceptable GradeInput does not authorize the current account to grade that student.
