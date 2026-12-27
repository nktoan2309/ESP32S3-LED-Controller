;; Wokwi API v1 digital high-side equivalent. E is tied to 3V3.
;; B=1 -> COM low (dark), B=0 -> COM high. No analog or storage delay.
(module
 (import "env" "pinInit" (func $init (param i32 i32) (result i32)))
 (import "env" "pinRead" (func $read (param i32) (result i32)))
 (import "env" "pinWrite" (func $write (param i32 i32)))
 (import "env" "pinWatch" (func $watch (param i32 i32) (result i32)))
 (memory (export "memory") 2)
 (table (export "__indirect_function_table") 2 funcref)
 (elem (i32.const 1) $change)
 (data (i32.const 32) "B\00E\00C\00")
 ;; wasm32 pin_watch_config_t at 48: userdata=C, edge=BOTH, callback=table[1].
 (data (i32.const 52) "\03\00\00\00\01\00\00\00")
 (func (export "__wokwi_api_version_1") (result i32) i32.const 1)
 (func $change (param $c i32) (param $p i32) (param $v i32)
   (call $write (local.get $c) (i32.eqz (local.get $v))))
 (func $boot (export "chipInit") (export "chip_init") (local $b i32) (local $c i32)
   (local.set $b (call $init (i32.const 32) (i32.const 0)))
   (drop (call $init (i32.const 34) (i32.const 0)))
   (local.set $c (call $init (i32.const 36) (i32.const 16)))
   (i32.store (i32.const 48) (local.get $c))
   (drop (call $watch (local.get $b) (i32.const 48)))
   (call $change (local.get $c) (local.get $b) (call $read (local.get $b))))
)
