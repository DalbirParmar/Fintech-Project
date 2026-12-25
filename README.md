<!-- # Fintech-Project


# Instructions (From Claude)
## Phase 0: Foundations (2 hours)

### Step 0.1: 
Make fake data. Problem: every later step needs messy, realistic input, and you cannot use real bank data in a public repository. Write a CSV of 300 to 500 invented transactions over six months. Plant the hard cases on purpose: merchant names with junk suffixes, three subscriptions that repeat monthly at the same amount, two unusually large charges, one exact duplicate row, one refund (a negative expense), and a description containing a comma inside quotation marks. Done when you can point at each planted case in the file. Learn: how banks export CSVs (date, description, amount, sometimes separate debit and credit columns).

### Step 0.2: 
Write the contract. Problem: the engine, database and API must agree on what a transaction is, or you will rewrite things in every phase. On one page, define the input columns the engine expects (and that their names are configurable), and the output fields: date, raw description, normalized merchant, amount, category, recurring flag, outlier flag. Decide that money is stored as a whole number of cents, never as a decimal. Decide the engine’s output format (one JSON document is simplest). Done when the page answers “what exactly goes in and what exactly comes out” with no gaps.

### Step 0.3: 
Set up the project. Problem: you need builds that work the same on your laptop and, later, in the cloud. Create one folder per part (engine, server, web, sql), put it under version control, and install a C++ compiler with a build tool, Node, and a local Postgres (running it in a container is easiest). Done when you can compile an empty C++ program, start an empty Node program, and connect to your local database. Learn: what a compiler and build tool each do, and how a container differs from a virtual machine.


## Phase 1: The C++ engine (16 hours)
The engine is a command-line program. It takes a file path and a settings file, prints its result to standard output, prints problems to standard error, and exits with a non-zero code on failure. Build it in small layers, running each one against your fake data before starting the next.

### Step 1.1: 
Read a file and print it back. Problem: before any logic, learn how C++ gets bytes from disk and reports failure. Open the file given on the command line, read it line by line, and count the lines. If the file does not exist, say so clearly and exit with an error. Done when it prints the right line count for your fake file and fails cleanly for a missing one. Learn: program arguments, file streams, strings, the difference between standard output and standard error, exit codes.

### Step 1.2: 
Parse CSV by hand. Problem: splitting on commas is wrong, because a quoted field can contain commas, doubled quotation marks and even line breaks. You must walk the text character by character and track whether you are inside quotes. Handle blank lines, a trailing newline, Windows line endings, and a row with too few or too many fields (report the line number, don’t crash). Done when your quoted-comma test row comes out as one field and a deliberately broken row produces a useful message. Learn: loops over characters, state variables, vectors of vectors, reading input without loading surprises into memory.

### Step 1.3: 
Map columns by name. Problem: every bank orders columns differently. Read the header row, look up which position holds the date, description and amount using names from a settings file, and fail clearly if a required column is missing. Done when you can swap to a CSV with shuffled columns and get the same result. Learn: maps (name to position), reading a small settings file, simple error handling.

### Step 1.4: 
Turn text into real values. Problem: dates and amounts arrive as text in inconsistent shapes. Convert each date into a year, month and day you can compare and group, and each amount into integer cents (watch for thousands separators, currency symbols, parentheses meaning negative, and whether expenses are negative or positive in this bank’s file). Reject impossible dates such as month 13. Done when every row of your fake file converts and each bad value is reported with its line. Learn: structs (your Transaction type), string-to-number conversion and its failure cases, why floating point is wrong for money.

### Step 1.5: 
Normalize merchant names. Problem: the same shop appears as many different strings, and recurring detection and categorization depend on matching them. Define rules that turn raw descriptions into a clean key: lowercase everything, strip digits, store numbers and reference codes, remove common prefixes such as payment-processor tags, collapse repeated spaces, and optionally map known aliases to a display name. Done when all the variants of your fake merchants collapse to one key each, and two genuinely different merchants stay separate. Learn: string searching and editing, character classification, a lookup table of aliases.

### Step 1.6: 
Categorize with keyword rules. Problem: assign every transaction one category, deterministically. Load rules from a file (category plus keywords), test the normalized merchant against them in a fixed priority order, and use “uncategorized” when nothing matches. Decide and document what happens when two rules match. Done when you can add a new keyword in the rules file and see the change with no recompiling. Learn: file-driven configuration, ordered rule evaluation, why rules live in data rather than in code.

### Step 1.7: 
Detect recurring charges. Problem: find merchants that charge you on a schedule. Group transactions by normalized merchant, sort each group by date, and check two things: are the gaps between charges close to a regular interval (about a week, month or year, with some tolerance for weekends and billing-day drift) and are the amounts the same or nearly the same. Require at least three occurrences before calling it recurring, so you don’t label coincidences. Done when your three planted subscriptions are flagged and a merchant you visit irregularly is not. Learn: grouping data by key, sorting with custom rules, date arithmetic (days between two dates), choosing tolerances and justifying them.

### Step 1.8: 
Flag outliers. Problem: decide what counts as “unusually large for its category”. For each category, compute the average and standard deviation of amounts, then flag any charge more than a chosen number of standard deviations above the average. Think through the edge cases: a category with only two transactions has no meaningful spread, and one huge charge distorts its own category’s average. Done when your two planted large charges are flagged and ordinary charges are not. Learn: the math of mean and standard deviation, doing a first pass to compute statistics and a second to apply them, minimum-sample rules.

### Step 1.9: 
Detect duplicates and write the output. Problem: produce one reliable result for the server. Give each transaction a fingerprint made from its date, amount and raw description (plus a counter if the same row legitimately appears twice in one file), so the database can later reject repeated imports. Then write everything as a single JSON document: transactions with their category and flags, a list of recurring merchants, and a list of warnings. You must handle JSON escaping yourself, since quotes and backslashes in descriptions will break the output otherwise. Done when another program can read your output without error. Learn: building text output safely, escaping, deterministic ordering.

### Step 1.10: 
Make it fast and test it. Problem: prove the engine handles scale. Generate a file with a million rows and time each layer; look for the slow part (usually repeated string copying or a poor choice of container) and fix it. Then write a handful of automated checks for the tricky cases from Phase 0. Done when a million rows finishes in seconds and your checks pass. Learn: timing a program, passing data by reference instead of copying, choosing between ordered and unordered containers, basic test structure.

## Phase 2: SQL database (5 hours)
The database is the permanent record. Build it by hand, with no ORM, and write the queries yourself.

### Step 2.1: 
Design the tables. Problem: decide what you store and how the pieces point at each other. You need four tables: imports (one row per uploaded file, with a filename, time and row count), categories (name, plus an optional monthly budget if you prefer to keep budgets with them), transactions (date, amount in cents, merchant, category, flags, a link to its import, and the fingerprint), and budgets (category and monthly limit). Choose a type for every column (integer cents for money, a date type for dates) and mark which columns may never be empty. Done when you can draw the four tables and their links on paper and explain each choice. Learn: primary keys, foreign keys, data types, normalization in plain terms.

### Step 2.2: 
Add constraints. Problem: stop bad data at the door instead of trusting your code. Put a uniqueness rule on the transaction fingerprint so a re-uploaded file cannot be counted twice, require amounts and dates to be present, and make a transaction’s category and import references valid. Done when an attempt to insert the same transaction twice is rejected by the database, not by your program. Learn: unique, not-null and foreign-key constraints, and how to insert while ignoring conflicts.

### Step 2.3: 
Load the fake data. Problem: you need real rows to write queries against. Insert the engine’s output (by hand or a throwaway script) for all six months. Done when counts per month match what you planted in the CSV.

### Step 2.4: 
Write the analytics queries. Problem: answer the dashboard’s questions with the database doing the work. Write these on your own, one at a time:

Spending per category for a chosen month (grouping and summing, joining to the category name).
Month-over-month change per category (a window function that looks at the previous month’s total for the same category).
The transactions inside one category and month, newest first (this feeds the drill-down).
Budget status: each category’s spend this month beside its limit, including categories with no spending (an outer join).
Done when each query’s answer matches a total you computed by hand. Learn: group by, joins, window functions, null handling, and how to read a query plan to see why one is slow.

### Step 2.5: 
Add indexes. Problem: a query that is instant on 500 rows can crawl on a million. Create indexes on the columns your queries filter and group by (date and category), then compare timing before and after on a large generated dataset. Done when you can say which index sped up which query. Learn: what an index is, and what it costs on writes.

## Phase 3: TypeScript backend (9 hours)
The server connects the browser, the engine and the database. TypeScript’s job is making the shape of your data explicit, so mistakes appear while you type instead of in production.

### Step 3.1: 
Model the data. Problem: the same idea (a transaction) must mean exactly the same thing in the database, the engine’s JSON and the browser. Define shared types for transaction, category, budget and summary that match your Phase 0 contract, and decide where the two sides import them from. Done when changing a field name in one place produces compile errors everywhere that needs updating. Learn: interfaces, type aliases, optional versus required fields, union types, how the compiler configuration affects strictness (turn strict mode on).

### Step 3.2: 
Start a web server with one route. Problem: understand how a request becomes a response. Create a server that answers a health-check route, and learn what a route, a method (GET versus POST), a status code and a JSON body are. Done when your browser or a command-line tool receives the health response. Learn: the request and response cycle, middleware, status codes, how to structure a project into routes and logic.

### Step 3.3: 
Connect to the database safely. Problem: send your Phase 2 queries from code without opening a security hole. Use a connection pool, pass user-supplied values as parameters (never glue them into the query text, or you invite SQL injection), and handle connection failures. Done when a route returns the monthly category totals from your real tables. Learn: connection pools, parameterized queries, mapping rows to your typed objects, asynchronous code (promises and async/await), and error handling for async failures.

### Step 3.4: 
Handle the upload. Problem: accept a file from a browser and keep it. Receive a multipart upload, enforce a maximum size and a file type, save the file to disk (cloud storage comes in Phase 4), and record a row in the imports table. Reject the request clearly if no file arrives. Done when uploading your fake CSV creates a stored file and an imports row. Learn: multipart form data, streaming versus buffering, input validation.

### Step 3.5: 
Run the engine from the server. Problem: call a separate program from Node and use its answer. Start the engine as a child process with the file path, collect its output, enforce a time limit, treat a non-zero exit code as failure, and parse the JSON into your typed objects. Be careful about what you pass as arguments: build them from values you control, not raw user input. Done when an upload triggers the engine and you can log the typed result. Learn: child processes, reading a process’s output streams, parsing and validating JSON at a trust boundary.

### Step 3.6: 
Insert results in one transaction. Problem: an import must be all-or-nothing, since a crash halfway would leave a half-saved month. Open a database transaction, insert every row (skipping fingerprints that already exist), update the import’s row counts, and commit, or roll back everything on any error. Report how many rows were new and how many were duplicates. Done when uploading the same file twice adds zero rows the second time, and a forced mid-import failure leaves the database unchanged. Learn: database transactions, rollback, batch inserts.

### Step 3.7: 
Build the read endpoints. Problem: give the frontend exactly what it needs and nothing more. Create endpoints for monthly summary, month-over-month change, transactions for a category and month, recurring charges, and flagged outliers, plus endpoints to read and set budgets. Validate every parameter (a month must look like a month). Done when each endpoint returns the figures you verified in Phase 2. Learn: REST naming, query and path parameters, consistent error responses, pagination.

### Step 3.8: 
Add simple authentication. Problem: this app holds financial data and will be on the public internet. Require a login or a secret token on every route, store secrets in environment variables rather than in the code, and keep the monthly-job endpoint behind its own separate secret. Done when requests without credentials are refused on every route. Learn: how tokens or sessions work, environment variables, why secrets never go in version control.

## Phase 4: Cloud deployment (6 hours)
Deploy early, with the app unfinished, because the first deploy always surfaces surprises. A working skeleton in the cloud beats a perfect app that only runs on your laptop.

### Step 4.1: 
Package the app. Problem: the cloud machine has none of your tools installed, so the app must carry its own environment. Write a container recipe that installs a C++ compiler, compiles the engine, installs Node and builds the server, then keeps only what is needed to run (a multi-stage build keeps the final image small). Done when the container runs on your laptop and processes an upload end to end. Learn: container images, build stages, why the compiled engine must be built for the same operating system it will run on.

### Step 4.2:
 Create the managed database. Problem: your data must survive restarts and be backed up. Create a managed Postgres instance, apply your table definitions to it, enable automatic backups, and restrict who can connect. Done when the server in the cloud reads and writes it. Learn: managed versus self-run databases, connection strings, network access rules, backup and restore.

### Step 4.3:
 Move uploaded files to private storage. Problem: a container’s own disk disappears when it restarts. Change the upload step to save files into a private storage bucket and have the engine read from a temporary local copy. Make sure the bucket is not publicly readable. Done when an upload survives a redeploy. Learn: object storage, access permissions, temporary files.

### Step 4.4: 
Handle configuration and secrets. Problem: the same code needs different settings on your laptop and in the cloud, and passwords must not live in the repository. Put the database address, storage name, login secret and webhook address into the platform’s secret settings and read them as environment variables. Done when no secret appears anywhere in your files or git history. Learn: secret managers, environment variables, rotating a leaked secret.

### Step 4.5: 
Deploy and verify. Problem: confirm the live app works over the internet with HTTPS. Deploy the container, hit the health route from outside, upload the fake file, and read the summary back. Add basic logging so you can see failures. Done when the full upload-to-summary loop works against the live URL. Learn: reading platform logs, health checks, cost controls (set a billing alert on day one).

## Phase 5: HTML and JavaScript frontend (7 hours)
The frontend has three pages and one chart. Keep it framework-free so you understand what the browser itself does.

### Step 5.1: 
Write the pages in HTML. Problem: structure content so it is understandable by people, screen readers and search engines. Build an upload page, a dashboard page and a budget settings page using meaningful elements (headings, a main region, labelled form fields, a real table for transactions) rather than generic boxes. Style it with plain CSS, minimally. Done when the pages are usable with only a keyboard and every form field has a visible label. Learn: semantic elements, forms and their fields, accessibility basics, basic CSS layout.

### Step 5.2: 
Fetch data with JavaScript. Problem: the page loads empty and must ask the API for data. Call your summary endpoint when the page opens, wait for the response, and put the results into the page. Show a loading message, and a friendly error message if the request fails or returns an empty month. Done when changing the month selector refreshes the numbers. Learn: the document object model, events, fetch and promises, handling failed requests, escaping text before inserting it into the page (to prevent script injection).

### Step 5.3: 
Draw the chart yourself. Problem: turn category totals into bars without a chart library. Decide the scale (the largest value fills the available height), compute each bar’s size, draw the bars and labels with SVG or a canvas, and handle a month with a single category or all zeros. Add the previous month’s value beside each bar, or a change indicator. Done when the chart is correct for your hand-checked totals and still looks sensible on a phone-width screen. Learn: SVG shapes or canvas drawing, simple scaling math, responsive layout.

### Step 5.4: 
Add the drill-down. Problem: let users go from a number to the evidence behind it. When a bar is clicked, request that category’s transactions for that month and show them in a table beneath the chart, with the recurring and outlier flags visible. Make bars reachable by keyboard too. Done when clicking each bar shows rows whose amounts add up to the bar’s total. Learn: event handling, passing parameters to requests, updating part of a page without reloading.

### Step 5.5: 
Wire the upload and budget forms. Problem: send a file and a few numbers to the server and tell the person what happened. Submit the upload, show how many rows were added and how many duplicates were skipped, and refresh the dashboard. Let the budget form read and save limits. Done when a complete round trip works from the browser alone. Learn: form submission with JavaScript, file inputs, progress and error feedback.

## Phase 6: Monthly job and notification API (3 hours)

### Step 6.1: 
Compare spending to budgets. Problem: decide in the server who is over budget. Add a protected endpoint that totals the previous month, compares each category with its limit, and builds a short summary (categories over budget, biggest changes, new recurring charges). Done when it correctly lists the over-budget categories in your fake data.

### Step 6.2: 
Call the external notification API. Problem: use someone else’s service reliably. Send the summary to a Discord webhook (or an email service), read the response, and handle failure: retry a limited number of times, and log the outcome instead of crashing. Done when a real message arrives in your channel. Learn: calling an outside API from your server, timeouts, retries, never printing the webhook address in logs.

### Step 6.3: 
Schedule it. Problem: it must run once a month without you. Create a scheduled cloud job that calls the protected endpoint with its secret. Make the job safe to run twice (a second run for the same month should not send a second message). Done when you trigger it manually in the cloud and see one summary, and a repeat does nothing.

## Phase 7: Tests and README (2 hours)

### Step 7.1: 
Test the risky logic. Problem: protect the parts where a silent mistake costs money. Keep your engine’s checks for parsing, normalization, recurring detection and outliers, and add a few server checks for duplicate import and the all-or-nothing transaction. Done when one command runs everything.

### Step 7.2: 
Write the README. Problem: show your reasoning, not just your code. Explain what the tool does, include a labelled diagram of the six-step flow, and give a one-sentence business reason for each technology (for example: C++ because compute cost matters at scale). State plainly that the demo uses fake data, that C++ is more than one person’s data needs, and what you would do next. Done when someone could run the project from your instructions alone.


# Data I/O (From Claude)
1. INPUT (CSV file uploaded to the engine)
Columns required: date, description, amount
- date: text, year-month-day (example: 2026-06-01)
- description: text, raw bank description, may contain commas inside quotes
- amount: decimal number with two places (example: 17.46)
Sign rule: positive = money spent, negative = refund.
Column names, date format and sign rule are set in a settings file,
not written into the C++ code.

2. OUTPUT (one JSON document printed by the engine)
Part A: transactions, each with
- date: real date, stored year-month-day
- amount_cents: whole number (17.46 becomes 1746), never a decimal
- raw_description: text exactly as it came in
- merchant: cleaned name (example: "burger barn")
- category: one category name, or "uncategorized"
- is_recurring: true or false
- is_outlier: true or false
- fingerprint: text, built from date + amount + raw description
  (+ a counter if the same row appears twice in one file)
Part B: recurring merchants, each with merchant, typical amount_cents, interval in days
Part C: warnings, each with line number and message

3. RULES
- Money is always whole cents. No decimals anywhere after parsing.
- Bad rows are skipped and reported in warnings. The engine never crashes on one.
- Exit code 0 = success. Non-zero = failure, with the reason on standard error.
- The database rejects repeated fingerprints, so re-uploading a file adds nothing.

4. DECISIONS TO FINISH
- Duplicate rows inside one file: [YOU DECIDE: keep both, or drop the second]
- Recurring: minimum charges = 3, interval tolerance = [YOU DECIDE: days]
- Outlier: flag above [YOU DECIDE: number] standard deviations, minimum [YOU DECIDE: number] transactions in a category
- Category list: [YOU DECIDE: e.g. groceries, dining, transport, subscriptions, shopping, travel, health, other]

 -->
