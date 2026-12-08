# Generated headers from Anclient, for unit_tests (t14, t17)

Copies of semantier_gen output. Do not edit; re-copy when the generator or the ASTs change.

| file | copied from |
| --- | --- |
| io/odysz/gen/anclient_settings.hpp | odys-z/anclient.cmake @7d65bfa src/io/odysz/gen/ |
| gen/doc_profile.hpp                | odys-z/Anclient @6d9c658 examples/example.slint/app/src/gen/ |
| gen/app_settings.hpp               | odys-z/Anclient @6d9c658 examples/example.slint/app/src/gen/ |

ASTs: tests/ast/domainsettings.ast.json, desktop-settings.ast.json, docprofile.ast.json
(from examples/example.slint/ast).

Not copies:

* `io/odysz/gen/doctier.hpp` only includes `expect/t_10_doctier.hpp`. unit_tests already
  has the doctier types (Device, ...) from there, and a second, different definition in
  the same binary would break the one-definition rule. (anclient.cmake's generated
  doctier.hpp adds SynDocollPort and `{}` initializers.)

* In `gen/app_settings.hpp`, `domains` has
  `dataAnclass="map<string, io.oz.anclient.app.DomainSettings"` (fully qualified, as in
  tests/ast/desktop-settings.ast.json), where the source had `map<string, DomainSettings`.
  The C++ member type stays `map<string, DomainSettings>`. Regenerate from the updated AST
  to get this upstream.
