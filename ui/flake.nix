{
  description = "SixDice: pure-QML Basecamp view over the sixdice_core module";

  inputs = {
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
    # This view needs sixdice_core. While the port is local and unpublished, point at the sibling
    # checkout (nix resolves it relative to this flake). Once games/sixdice is on a public commit,
    # pin it the way games/bubble and games/skyway do:
    #   sixdice_core.url = "github:<owner>/gamekit/<commit>?dir=games/sixdice/core";
    sixdice_core.url = "path:../core";
    sixdice_core.inputs.logos-module-builder.follows = "logos-module-builder";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosQmlModule {
      src = ./.;
      configFile = ./metadata.json;
      flakeInputs = inputs;
    };
}
