class Reef < Formula
  desc "Interactive 3D aquarium wallpaper with persistent fish growth"
  homepage "https://github.com/yungteff/homebrew-reef"
  license "MIT"
  head "https://github.com/yungteff/homebrew-reef.git", branch: "main"

  depends_on :macos

  def install
    system "make", "install", "PREFIX=#{prefix}"
  end

  test do
    assert_match "Reef ", shell_output("#{bin}/reef --version")
  end
end
