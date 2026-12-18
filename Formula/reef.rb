class Reef < Formula
  desc "Interactive 3D aquarium wallpaper with persistent fish growth"
  homepage "https://github.com/"
  license "MIT"
  # The tap and source are the same repository. Build the tapped checkout.
  head "file://#{File.expand_path("..", __dir__)}", using: :git, branch: "main"

  depends_on :macos

  def install
    system "make", "install", "PREFIX=#{prefix}"
  end

  test do
    assert_match "Reef ", shell_output("#{bin}/reef --version")
  end
end
