{
  description = "sixdice_core: Basecamp core module for SixDice (six dice, fifteen categories, on gamekit)";

  inputs = {
    # Basecamp 0.3.x and newer: the module builder release the other gamekit games use.
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
    # Delivery 0.4 or newer is required for the leaderboard and the RLN claim.
    delivery_module.url = "github:logos-co/logos-delivery-module/v0.4.0";
    rln_module.follows = "delivery_module/rln_module";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosModule {
      src = ./.;
      configFile = ./metadata.json;
      flakeInputs = inputs;
    };
}
