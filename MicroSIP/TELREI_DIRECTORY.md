# Telrei app: built in company directory

The Telrei app (2026-12-20 build and later) loads the company directory by itself.
Nothing is typed by the user. This file says what the server has to answer.

## What the app sends

About when the extension registers, and again every 15 to 30 minutes:

    GET https://edge1.telrei.com/app/telrei_directory/directory.php
        ?v=1&domain=<tenant domain>&ext=<extension>&ts=<unix time>&token=<hex>&sequence=<n>

- `domain`  the tenant domain the user typed, lower case (example: laaa.telrei.com)
- `ext`     the extension, lower case (example: 5700)
- `ts`      the PC's clock as unix time, in seconds
- `token`   SHA-256 of the UTF-8 text `<ext>:<domain>:<ts>:<SIP password>`, lower case hex
- The host is the server the account is connected to (from the DNS SRV lookup of the client domain,
  see below), or the host part of TELREI_SIP_SERVER in define.h when there is no record.

The SIP password is never sent. The app only accepts a valid certificate from
*.telrei.com, so the web server on edge1 needs a real certificate for edge1.telrei.com.

## What the server should do

1. Reject the request if `ts` is more than about 10 minutes from the server's clock.
2. Look up the extension in that domain and read its SIP password.
3. Build the same SHA-256 text and compare it with `token` (use hash_equals in PHP).
4. If it matches, answer with the extensions of that domain only, as JSON:

       {"refresh":1800,"items":[
         {"name":"Front Desk","number":"502"},
         {"name":"Office","number":"503"}
       ]}

   `refresh` is how many seconds until the app asks again (60 or more).
   Other fields MicroSIP understands per item: firstname, lastname, phone, mobile, email, comment.
5. On any failure answer 403 or 404. The app stays quiet and tries again in 15 minutes.

PHP check, for reference:

    $expected = hash('sha256', strtolower($ext).':'.strtolower($domain).':'.$ts.':'.$sip_password);
    $ok = hash_equals($expected, strtolower($_GET['token']));

## Notes

- If a user types an address in Settings, "Directory of Users", that address is used instead.
- Until the page exists, the app shows no error. Contacts appear on their own once it does,
  within 15 minutes or as soon as the app is reopened.
