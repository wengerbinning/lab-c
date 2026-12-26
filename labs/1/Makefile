
world:

#
#
#
targets += tcp_server_single_conn
tcp_server_single_conn-objs := src/tcp/server_single_conn.o

targets += tcp_server_multis_conn
tcp_server_multis_conn-objs := src/tcp/server_multis_conn.o

targets += tcp_client_single_conn
tcp_client_single_conn-objs := src/tcp/client_single_conn.o

targets += udp_server_single_conn
udp_server_single_conn-objs := src/udp/server_single_conn.o

targets += udp_server_multis_conn
udp_server_multis_conn-objs := src/udp/server_multis_conn.o

targets += udp_client_single_conn
udp_client_single_conn-objs := src/udp/client_single_conn.o

#
#
#

build_dir ?= .build
-include $(wildcard $(build_dir)/*/*.d)
IS_DIR = $(wildcard $(1)/.)

# <build> <target>
define TARGET_COMP
ifeq ($(call IS_DIR,$(2)),)
$(1)/$(2)/%.o: cflags  = -g
$(1)/$(2)/%.o: cflags += $$(CFLAGS)
$(1)/$(2)/%.o: cppflags = -Iinclude $$(CPPFLAGS) -DTARGET=$(2)
$(1)/$(2)/%.o: %.c
	@mkdir -p $$(@D)
	@$$(CC) -c -MMD -MP $$(cflags) $$(cppflags) -o $$@ $$<
	@echo "[CC] $$<"
endif
endef

# <build> <target>
define TARGET_LINK
ifneq ($(call IS_DIR,$(2)),)
  $(2): FORCE
	$$(MAKE) -C $$@
  $(2)-clean:
	$$(MAKE) -C $$(firstword $$(subst -, ,$$@)) $$(lastword $$(subst -, ,$$@))
else
  clean-files += $(2)
  $(2): cflags  = -g
  $(2): cflags += $$(CFLAGS)
  $(2): ldflags = $$(LDFLAGS)
  $(2): $$(foreach o,$$(if $$($(2)-objs),$$($(2)-objs),$(2).o),$(build_dir)/$(2)/$$(o))
	@$$(CC) -o $$@ $$(cflags) $$(ldflags) $$^ $$($(2)-libs)
	@echo "[LD] $$@"
endif
endef

###
$(foreach target,$(targets),$(eval $(call TARGET_COMP,$(build_dir),$(target))))
$(foreach target,$(targets),$(eval $(call TARGET_LINK,$(build_dir),$(target))))
world: $(targets)

clean: $(foreach target,$(targets),$(if $(call IS_DIR,$(target)),$(target)-clean))
	-$(if $(call IS_DIR, $(build_dir)),rm -rf $(build_dir))
	-$(if $(clean-files),rm -rf $(clean-files))

distclean: clean

FORCE:
.PHONY: $(phonys) world clean distclean FORCE
