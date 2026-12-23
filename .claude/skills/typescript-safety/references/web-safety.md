# Client-side web safety

The `typescript-safety` rules for code that runs in a browser and handles markup, URLs, configuration, tokens and
sessions.

- **[TSAFE.R40 sanitise-injected-html]** Never pass data to `dangerouslySetInnerHTML`, `innerHTML`,
  `insertAdjacentHTML` or `document.write` without first passing it through a named sanitiser.
- **[TSAFE.R41 allowlist-url-sinks]** Place a user- or data-supplied value in `href`, `src`, `window.location` or a
  router redirect only after checking its scheme or origin against an allowlist.
- **[TSAFE.R42 no-secrets-in-bundle]** Never expose a secret (a service-role key, a private API key, a signing secret)
  through the bundler's public environment prefix (`VITE_`, `NEXT_PUBLIC_`, `REACT_APP_`).
- **[TSAFE.R43 server-side-authorization]** Never rely on a client-side check to protect data; enforce the access rule
  on the server, and say where.
- **[TSAFE.R44 no-token-leaks]** Never write an access token, refresh token or session secret to storage or to a log
  from project code.
  - Exception: the auth library's own session persistence.
- **[TSAFE.R45 handle-session-expiry]** Handle session expiry on every write path, so a signed-out user's write fails
  visibly instead of silently.

### [TSAFE.R40 sanitise-injected-html]

Each of these sinks parses its argument as markup and runs any script it can reach. React escapes text children; it
does not escape these.

### [TSAFE.R41 allowlist-url-sinks]

A `javascript:` URL in an `href` runs script on click, and a redirect target taken from the query string after sign-in
is an open redirect. Check the parsed URL's scheme and origin, not a prefix of the raw string.

### [TSAFE.R42 no-secrets-in-bundle]

Everything under the public prefix is compiled into the bundle every visitor downloads.

### [TSAFE.R43 server-side-authorization]

Hiding a button is not access control: the request it would have sent can be sent by hand. A comment or a code path
that relies on the client check to protect data is the defect; the fix names where the server-side check lives.
