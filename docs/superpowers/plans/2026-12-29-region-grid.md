# Region grid implementation plan
Goal: two native GD columns with a fixed reset, gold selection and check.
Geode C++: DVSRegionSelectPopup.cpp/.hpp only. Preserve callback, language and flags.
- [ ] Check existing layout against two columns and pinned reset.
- [ ] Place 11 regions in six rows, fit names in two lines and keep reset outside ScrollLayer.
- [ ] Build and test selection, last row and reset in isolated GD before installation.
