wireless_password_rules_dependency = declare_dependency(
    link_with: static_library('wireless-password-rules', 'wireless-password-rules.c', dependencies: wireless_network_list_dependency),
    include_directories: include_directories('.'),
    dependencies: [wireless_network_list_dependency],
)

test(
    'wireless-password-rules',
    executable('test-wireless-password-rules', 'tests/test-wireless-password-rules.c', dependencies: wireless_password_rules_dependency),
    protocol: 'tap',
    env: test_environment,
)
