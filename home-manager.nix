cmdtap:

{ config, lib, ... }:

{
  options.services.cmdtap.enable = lib.mkEnableOption "cmdtap";

  config = lib.mkIf config.services.cmdtap.enable {
    launchd.agents.cmdtap = {
      enable = true;
      config = {
        ProgramArguments = [ "${cmdtap}/Applications/cmdtap.app/Contents/MacOS/cmdtap" ];
        RunAtLoad = true;
        # cmdtap exits when it lacks a permission and relies on being restarted.
        KeepAlive = true;
        StandardErrorPath = "${config.home.homeDirectory}/Library/Logs/cmdtap.log";
      };
    };
  };
}
