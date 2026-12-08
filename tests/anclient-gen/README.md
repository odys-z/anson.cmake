# Generated headers from Anclient, for unit_tests (t14, t17)

Copies of semantier_gen output. Do not edit; re-copy when the generator or the ASTs change.

| file | copied from |
| --- | --- |
| io/odysz/gen/anclient_settings.hpp | odys-z/anclient.cmake src/io/odysz/gen/ |
| gen/doc_profile.hpp                | odys-z/Anclient examples/example.slint/app/src/gen/ |
| gen/app_settings.hpp               | odys-z/Anclient examples/example.slint/app/src/gen/ |

ASTs: tests/ast/domainsettings.ast.json, desktop-settings.ast.json, docprofile.ast.json
(from examples/example.slint/ast).

Not a copy:

* `io/odysz/gen/doctier.hpp` only includes `expect/t_10_doctier.hpp`. unit_tests already
  has the doctier types (Device, ...) from there, and a second, different definition in
  the same binary would break the one-definition rule. (anclient.cmake's generated
  doctier.hpp adds SynDocollPort and `{}` initializers.)
* `io/odysz/gen/semantier.hpp` only includes `expect/semantier.hpp`, the expected
  jserv-gen output for the jsession types (JProfile, AnSessionReq, ...), used by t09 and
  by `gen/doc_profile.hpp`. It was `src/io/odysz/gen/semantier.hpp`; it moved here so the
  anson library no longer ships a header at the same include path as anclient.cmake's
  generated semantier.hpp.
