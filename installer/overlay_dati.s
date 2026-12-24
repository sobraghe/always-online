// BT Switch, l'overlay facoltativo, dentro l'installatore
    .section .rodata.bt_ovl,"a"
    .balign 16
    .global bt_ovl
bt_ovl:
    .incbin "bt-switch.ovl"
    .global bt_ovl_fine
bt_ovl_fine:
